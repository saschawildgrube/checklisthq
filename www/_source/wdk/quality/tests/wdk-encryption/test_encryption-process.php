<?php

	require_once(GetWDKDir()."wdk_encryption-asymmetric.inc");

	// Exposes wrapper behavior without generating keys or modifying keyrings.
	class CEncryptionProcessProbe extends CAsymmetricEncryptionEngineGPG
	{
		public $m_arrayCall = array();

		function StatusFingerprint($strStatus, $strOperation, &$strFingerprint)
		{
			return $this->GPG_StatusFingerprint($strStatus, $strOperation, $strFingerprint);
		}

		function ParseVersion($strOutput, &$strVersion)
		{
			return $this->GPG_ParseVersion($strOutput, $strVersion);
		}

		function BuildInput($strName, $strComment, $strEmail, $strPassword, &$strInput)
		{
			return $this->GPG_MakeUnattendedKeyGenInput(
				$strName, $strComment, $strEmail, $strPassword, $strInput);
		}

		function ImportInput($strKey)
		{
			return $this->GPG_ImportKey("test", $strKey, $strKeyID);
		}

		function DecryptInput($strCiphertext, $strPassword, &$strOutput)
		{
			return $this->GPG_Decrypt("test", $strCiphertext, "12345678", $strPassword, $strOutput);
		}

		protected
		function GPG_ProcessExecute($arrayParams, $strStdin, &$arrayResult, $arrayExtraInput)
		{
			$this->m_arrayCall = array($arrayParams, $strStdin, $arrayExtraInput);
			$arrayResult = array
			(
				"command" => NULL,
				"stdout" => "plaintext-marker",
				"stderr" => "gpg: key 12345678: imported",
				"return" => 0
			);
			return true;
		}
	}

	class CModernEncryptionProcessProbe extends CAsymmetricEncryptionEngineGPG
	{
		public $m_arrayCalls = array();
		public $m_bDeleted = false;
		public $m_nFailCall = 0;

		function Generate($strPassword, &$strPrivate, &$strPublic)
		{
			return $this->GPG_ModernCreateKeyPair(
				"Test User", "Comment", "test@example.com", $strPassword, $strPrivate, $strPublic);
		}

		protected
		function GPG_CreateOperationHome(&$strHome)
		{
			$strHome = "/unused/operation";
			return true;
		}

		protected
		function GPG_DeleteOperationHome($strHome)
		{
			$this->m_bDeleted = true;
			return true;
		}

		protected
		function GPG_ModernRun($strHome, $arrayParams, $strInput, $strPassword, $bStatusOnStdout, &$arrayResult)
		{
			$this->m_arrayCalls[] = array($arrayParams, $strInput, $strPassword, $bStatusOnStdout);
			if (count($this->m_arrayCalls) == $this->m_nFailCall)
			{
				return false;
			}
			$arrayResult = array("stdout" => "", "stderr" => "", "return" => 0);
			if (in_array("--generate-key", $arrayParams, true))
			{
				$arrayResult["stdout"] = "[GNUPG:] KEY_CREATED B ".str_repeat("A", 40)."\n";
			}
			elseif (in_array("--export-secret-keys", $arrayParams, true))
			{
				$arrayResult["stdout"] = "-----BEGIN PGP PRIVATE KEY BLOCK-----\nfixture\n-----END PGP PRIVATE KEY BLOCK-----";
			}
			else
			{
				$arrayResult["stdout"] = "-----BEGIN PGP PUBLIC KEY BLOCK-----\nfixture\n-----END PGP PUBLIC KEY BLOCK-----";
			}
			return true;
		}
	}

	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct("WDK GnuPG process boundary");
		}

		function Check($bResult, $strLabel)
		{
			if (!$bResult)
			{
				$this->Trace($strLabel);
				$this->SetResult(false);
			}
		}

		function OnInit()
		{
			parent::OnInit();
			$this->SetActive(true);
			$this->SetResult(false);
			if (PHP_VERSION_ID < 70400)
			{
				$this->Trace("Process tests require PHP 7.4 or newer.");
				return false;
			}
			if (DIRECTORY_SEPARATOR == '\\')
			{
				$this->Trace("Process tests require POSIX pipes.");
				return false;
			}
			$this->SetResult(true);
			return true;
		}

		function OnTest()
		{
			parent::OnTest();
			// A fixed shell program is only the test child. Test data is always
			// supplied as literal arguments or pipe input, never as shell source.
			$strMarker = "literal ' \" ; & | \$HOME \$(ignored) ".chr(96)."ignored".chr(96)." UTF-8: \xc3\xa4";
			$arrayResult = ProcessExecute(
				array
				(
					"command" => "/bin/sh",
					"params" => array("-c", 'printf "%s" "$1"', "wdk-test", $strMarker)
				)
			);
			$bResult = ($arrayResult !== false);
			$this->Check($bResult, "Literal argument process failed.");
			$this->Check($arrayResult["stdout"] === $strMarker, "Arguments were not preserved literally.");
			$this->Check($arrayResult["command"] === NULL, "Process metadata contains arguments.");
			$this->Check($arrayResult["return"] === 0, "Unexpected child exit code.");

			$modern = new CModernEncryptionProcessProbe("/unused/gpg", "/unused/");
			$this->Check($modern->Generate($strMarker, $strPrivate, $strPublic), "Modern generation orchestration failed.");
			$this->Check($modern->m_bDeleted, "Successful generation did not clean up.");
			$this->Check(count($modern->m_arrayCalls) === 3, "Generation did not export both keys.");
			$this->Check(strpos($modern->m_arrayCalls[0][1], "Passphrase:") === false, "Modern batch input contains a passphrase directive.");
			$this->Check(strpos($modern->m_arrayCalls[0][1], $strMarker) === false, "Modern batch input contains the secret.");
			$this->Check($modern->m_arrayCalls[0][2] === $strMarker, "Key generation did not supply the dedicated passphrase input.");
			$this->Check($modern->m_arrayCalls[1][2] === $strMarker, "Private-key export did not receive its passphrase.");
			$this->Check($modern->m_arrayCalls[2][2] === NULL, "Public-key export received an unnecessary secret.");
			$modern = new CModernEncryptionProcessProbe("/unused/gpg", "/unused/");
			$modern->m_nFailCall = 2;
			$strPrivate = "stale";
			$strPublic = "stale";
			$this->Check($modern->Generate($strMarker, $strPrivate, $strPublic) === false, "Failed export was accepted.");
			$this->Check($modern->m_bDeleted, "Failed generation did not clean up.");
			$this->Check($strPrivate === "", "Failed generation exposed partial private-key output.");
			$this->Check($strPublic === "", "Failed generation exposed partial public-key output.");

			$strLarge = str_repeat("0123456789abcdef", 32768);
			$arrayResult = ProcessExecute(
				array
				(
					"command" => "/bin/sh",
					"params" => array("-c", 'cat <&3 >&2; cat'),
					"stdin" => $strLarge,
					"extrainput" => array(3 => $strLarge)
				)
			);
			$bResult = ($arrayResult !== false);
			$this->Check($bResult, "Concurrent pipe transfer failed.");
			$this->Check($arrayResult["stdout"] === $strLarge, "Stdin or stdout was truncated.");
			$this->Check($arrayResult["stderr"] === $strLarge, "Dedicated input or stderr was truncated.");

			$arrayResult = ProcessExecute(
				array
				(
					"command" => "/bin/sh",
					"params" => array("-c", "exit 7")
				)
			);
			$bResult = ($arrayResult !== false);
			$this->Check($bResult, "Nonzero exit was confused with process transport failure.");
			$this->Check($arrayResult["return"] === 7, "Child exit status was lost.");
			$this->Check(
				ProcessExecute(
					array
					(
						"command" => "/bin/sh",
						"params" => array("bad\0argument")
					)
				) === false,
				"NUL argument was accepted.");

			$probe = new CEncryptionProcessProbe("/unused/gpg", "/unused/");
			$strFingerprintExpected = str_repeat("0123456789ABCDEF", 2)."01234567";
			$this->Check(
				$probe->StatusFingerprint("[GNUPG:] KEY_CREATED B ".$strFingerprintExpected."\n", "KEY_CREATED", $strFingerprint),
				"Machine-readable key creation status was rejected.");
			$this->Check($strFingerprint === $strFingerprintExpected, "Key fingerprint was truncated.");
			$this->Check(
				$probe->StatusFingerprint("[GNUPG:] IMPORT_OK 17 ".$strFingerprintExpected."\n", "IMPORT_OK", $strFingerprint),
				"Machine-readable private-key import status was rejected.");
			$this->Check(
				$probe->StatusFingerprint("gpg: key 01234567: imported", "IMPORT_OK", $strFingerprint) === false,
				"Human-readable diagnostics were treated as machine status.");
			foreach (array("1.4.23", "2.0.31", "2.2.4", "2.2.40", "2.4.7") as $strExpectedVersion)
			{
				$this->Check(
					$probe->ParseVersion("gpg (GnuPG) ".$strExpectedVersion."\n", $strVersion),
					"GnuPG release banner was rejected.");
				$this->Check($strVersion === $strExpectedVersion, "Incorrect GnuPG version parsed.");
			}
			$this->Check(
				$probe->ParseVersion("gpg (GnuPG) 2.0.4-svn0\n", $strVersion),
				"Legacy version suffix was rejected.");
			$this->Check(
				$probe->ParseVersion("not a GnuPG version", $strVersion) === false,
				"Invalid version output was accepted.");
			$this->Check(
				$probe->BuildInput("Test User", "Comment", "test@example.com", $strMarker, $strInput),
				"Valid batch input was rejected.");
			$this->Check(
				strpos($strInput, "Passphrase: ".$strMarker."\n") !== false,
				"Batch passphrase was modified.");
			foreach (array("\n", "\r", "\0") as $strControl)
			{
				$this->Check(
					$probe->BuildInput("Test".$strControl."User", "", "test@example.com", "password", $strInput) === false,
					"Control character in key-generation name was accepted.");
				$this->Check(
					$probe->BuildInput("Test User", "a".$strControl."b", "test@example.com", "password", $strInput) === false,
					"Control character in key-generation comment was accepted.");
				$this->Check(
					$probe->BuildInput("Test User", "", "a".$strControl."b", "password", $strInput) === false,
					"Control character in key-generation email was accepted.");
				$this->Check(
					$probe->BuildInput("Test User", "", "test@example.com", "a".$strControl."b", $strInput) === false,
					"Control character in key-generation password was accepted.");
				$this->Check(
					$probe->DecryptInput("ciphertext", "a".$strControl."b", $strOutput) === false,
					"Control character in decryption password was accepted.");
			}
			$this->Check($probe->ImportInput($strMarker), "Import wrapper failed.");
			$this->Check($probe->m_arrayCall[1] === $strMarker, "Import data did not use stdin.");
			$this->Check($probe->DecryptInput("ciphertext-marker", $strMarker, $strOutput), "Decrypt wrapper failed.");
			$this->Check($probe->m_arrayCall[1] === "ciphertext-marker", "Ciphertext did not use stdin.");
			$this->Check($probe->m_arrayCall[2][3] === $strMarker."\n", "Passphrase did not use its dedicated pipe.");
			$this->Check(in_array($strMarker, $probe->m_arrayCall[0], true) === false, "Passphrase was included in arguments.");
			$this->Check(strpos($probe->GetTraceLog(), $strMarker) === false, "Wrapper traced the passphrase.");
			$this->Check(strpos($probe->GetTraceLog(), "plaintext-marker") === false, "Wrapper traced plaintext.");

			// The controlled child ignores GNUPGHOME; no working directory is accessed.
			$engine = new CAsymmetricEncryptionEngineGPG("/bin/sh", "/unused/");
			$bResult = $engine->GPG_ShellExecute(
				array("-c", 'printf "%s" "$1"; printf "%s" "$1" >&2', "wdk-test", $strMarker),
				"", $arrayResult);
			$this->Check($bResult, "GPG adapter rejected a successful child.");
			$this->Check(strpos($engine->GetTraceLog(), $strMarker) === false, "GPG adapter traced sensitive output.");
			$this->Check(
				$engine->GPG_ShellExecute(array("-c", "exit 7"), "", $arrayResult) === false,
				"GPG adapter accepted an unsuccessful child.");
		}
	}