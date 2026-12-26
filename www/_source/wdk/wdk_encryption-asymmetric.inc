<?php

	require_once(GetWDKDir()."wdk_shell.inc");
	require_once(GetWDKDir()."wdk_random.inc");
	require_once(GetWDKDir()."wdk_hash.inc");
	require_once(GetWDKDir()."wdk_mail.inc");

	interface IAsymmetricEncryptionEngine
	{
		public
		function SelfTest();
		
		public
		function CreateKeyPair(
			$strRealName,
			$strComment,
			$strEmail,
			$strPassword,
			&$strPrivateKey,
			&$strPublicKey);
		
		public
		function Encrypt(
			$strPayload,
			$strPublicKey,
			&$strEncryptedPayload);
		
		public
		function Decrypt(
			$strEncryptedPayload,
			$strPrivateKey,
			$strPassword,
			&$strPayload);
		
	}
	





	/*
	
		Some sources that were helpful while developing the gpg wrapper:
		http://www.alt-php-faq.org/local/65/
		http://cvs.gnupg.org/cgi-bin/viewcvs.cgi/trunk/doc/DETAILS?rev=5109&root=GnuPG&view=markup
		http://devzone.zend.com/article/1265

	*/

	class CAsymmetricEncryptionEngineGPG
		extends CTraceLog
		implements IAsymmetricEncryptionEngine
	{
		private $m_strEnginePath;
		private $m_strWorkingDir;
		private $m_strRandomSeedFileOption;
		private $m_strVersion = "";
		private $m_arrayOperationHomes = array();
				
		function __construct(
			$strEnginePath,
			$strWorkingDir)
		{
			parent::__construct();
			CheckSafeMode(true);
			$this->m_strEnginePath = $strEnginePath;
			$this->m_strWorkingDir = $strWorkingDir;
			//$this->m_strRandomSeedFileOption = "";
			$this->m_strRandomSeedFileOption = "--no-random-seed-file";
		}
		
		function Trace($strTrace)
		{
			parent::Trace($strTrace);
		}
		
		function SelfTest()
		{
			if (IsDirectoryReadWriteAccess($this->m_strWorkingDir) == false)
			{
				$this->Trace("SelfTest: IsDirectoryReadWriteAccess(\"$this->m_strWorkingDir\") returned false.");
				return false;	
			}
			
			
			return $this->GPG_DetectVersion();
		}

		protected
		function GPG_DetectVersion()
		{
			if ($this->m_strVersion != "")
			{
				return true;
			}
			$arrayResult = ProcessExecute(
				array
				(
					"command" => $this->m_strEnginePath,
					"params" => array("--version"),
					"env" => array("GNUPGHOME" => $this->m_strWorkingDir)
				)
			);
			$bResult = ($arrayResult !== false);
			if (!$bResult)
			{
				$this->Trace("GPG_DetectVersion: process execution failed.");
				return false;
			}
			if ($arrayResult["return"] !== 0)
			{
				$this->Trace("GPG_DetectVersion: nonzero exit code.");
				return false;
			}
			if (!$this->GPG_ParseVersion($arrayResult["stdout"], $this->m_strVersion))
			{
				$this->Trace("GPG_DetectVersion: invalid version response.");
				return false;
			}
			$this->Trace("GnuPG ".$this->m_strVersion." detected.");
			return true;
		}

		protected
		function GPG_ParseVersion($strOutput, &$strVersion)
		{
			$strVersion = "";
			$arrayMatches = array();
			// Distribution suffixes and patch releases must not require a code update.
			if (preg_match('/^gpg \(GnuPG[^)\r\n]*\) ([0-9]+\.[0-9]+(?:\.[0-9]+)?)(?=[^0-9.]|$)/m', $strOutput, $arrayMatches) !== 1)
			{
				return false;
			}
			$strVersion = $arrayMatches[1];
			return true;
		}

		function CreateKeyPair(
			$strRealName,
			$strComment,
			$strEmail,
			$strPassword,
			&$strPrivateKey,
			&$strPublicKey)
		{
			if (!$this->GPG_DetectVersion())
			{
				return false;
			}
			if (version_compare($this->m_strVersion, "2.1", ">="))
			{
				return $this->GPG_ModernCreateKeyPair(
					$strRealName, $strComment, $strEmail, $strPassword,
					$strPrivateKey, $strPublicKey);
			}
			$strFileNameCore = MakeNumericToken(10);
		
			$strKeyID = "";
			$bResult = $this->GPG_CreateKeyPair(
				$strFileNameCore,
				$strRealName,
				$strComment,
				$strEmail,
				$strPassword,
				$strKeyID);
			if ($bResult != true)
			{
				$this->Trace("CreateKeyPair: GPG_CreateKeyPair returned false.");
				$this->GPG_DeleteFiles($strFileNameCore);
				return false;	
			}
			
			$strPrivateKey = "";
			$strPublicKey = "";
			$bResult = $this->GPG_ExportKeyPair(
				$strFileNameCore,
				$strKeyID,
				$strPrivateKey,
				$strPublicKey);
				
			$this->GPG_DeleteFiles($strFileNameCore);
			
			if ($bResult != true)
			{
				$this->Trace("CreateKeyPair: GPG_ExportKeyPair returned false.");
				return false;	
			}
			
			if ($strPrivateKey == "")
			{
				$this->Trace("CreateKeyPair: GPG_ExportKeyPair returned empty private key.");
				return false;	
			}
			if ($strPublicKey == "")
			{
				$this->Trace("CreateKeyPair: GPG_ExportKeyPair returned empty public key.");
				return false;	
			}
			$this->Trace("CreateKeyPair: Successfully completed.");
			return true;
		}
		
		function Encrypt(
			$strPayload,
			$strPublicKey,
			&$strEncryptedPayload)
		{
			if (!$this->GPG_DetectVersion())
			{
				return false;
			}
			if (version_compare($this->m_strVersion, "2.1", ">="))
			{
				return $this->GPG_ModernCrypt(false, $strPayload, $strPublicKey, NULL, $strEncryptedPayload);
			}
			$strFileNameCore = MakeNumericToken(10);
			$strPublicKeyID = "";
			$bResult = $this->GPG_ImportKey(
				$strFileNameCore,
				$strPublicKey,
				$strPublicKeyID);
			if ($bResult != true)
			{
				$this->GPG_DeleteFiles($strFileNameCore);
				$this->Trace("Encrypt: GPG_ImportKey returned false.");
				return false;	
			}
			
			$bResult = $this->GPG_Encrypt(
				$strFileNameCore,
				$strPayload,
				$strPublicKeyID,
				$strEncryptedPayload);
			
			$this->GPG_DeleteFiles(
				$strFileNameCore);
				
			if ($bResult != true)
			{
				$this->Trace("Encrypt: GPG_Encrypt returned false.");
				return false;	
			}

			return true;
		}
		
		function Decrypt(
			$strEncryptedPayload,
			$strPrivateKey,
			$strPassword,
			&$strPayload)
		{
			$strPayload = "";
			
			if (!$this->GPG_DetectVersion())
			{
				return false;
			}
			if (version_compare($this->m_strVersion, "2.1", ">="))
			{
				return $this->GPG_ModernCrypt(true, $strEncryptedPayload, $strPrivateKey, $strPassword, $strPayload);
			}
			$strFileNameCore = MakeNumericToken(10);
			$strPrivateKeyID = "";
			
			// 1. Import private key to key ring
			$bResult = $this->GPG_ImportKey(
				$strFileNameCore,
				$strPrivateKey,
				$strPrivateKeyID);
			if ($bResult != true)
			{
				$this->GPG_DeleteFiles($strFileNameCore);
				$this->Trace("Decrypt: GPG_ImportKey returned false.");
				return false;	
			}
				
			// 2. Decrypt the message using the private key
			$bResult = $this->GPG_Decrypt(
				$strFileNameCore,
				$strEncryptedPayload,
				$strPrivateKeyID,
				$strPassword,
				$strPayload);

			// 3. Delete the key file
			$this->GPG_DeleteFiles($strFileNameCore);
				
			if ($bResult == false)
			{
				$this->Trace("Decrypt: GPG_Decrypt returned false.");
				return false;	
			}
			$this->Trace("Decrypt: Successfully completed.");
			return true;	
		}
			
		protected
		function GPG_CreateOperationHome(&$strHome)
		{
			$strHome = "";
			$strBase = realpath($this->m_strWorkingDir);
			if ($strBase === false)
			{
				return false;
			}
			for ($nAttempt = 0; $nAttempt < 3; $nAttempt++)
			{
				$strCandidate = rtrim($strBase, "/")."/wdk-gpg-".MakeNumericToken(20);
				$ea = new CErrorAmnesty();
				$ea->Start();
				$bCreated = mkdir($strCandidate, 0700);
				$ea->End();
				if ($bCreated)
				{
					$strHome = $strCandidate;
					$this->m_arrayOperationHomes[$strHome] = true;
					return true;
				}
			}
			$this->Trace("GPG: cannot create a private operation directory.");
			return false;
		}

		private
		function GPG_RemoveOperationTree($strDirectory)
		{
			$arrayEntries = ReadDirectory($strDirectory."/");
			if (!is_array($arrayEntries))
			{
				return false;
			}
			$bResult = true;
			foreach ($arrayEntries as $strName)
			{
				$strPath = $strDirectory."/".rtrim($strName, "/");
				if (is_link($strPath))
				{
					if (!DeleteFile($strPath))
					{
						$bResult = false;
					}
				}
				else
				{
					if (IsDirectory($strPath."/"))
					{
						if (!$this->GPG_RemoveOperationTree($strPath))
						{
							$bResult = false;
						}
					}
					else
					{
						// GnuPG homes can contain sockets as well as regular files.
						if (!DeleteFile($strPath))
						{
							$bResult = false;
						}
					}
				}
			}
			if (!rmdir($strDirectory))
			{
				$bResult = false;
			}
			return $bResult;
		}

		protected
		function GPG_DeleteOperationHome($strHome)
		{
			// Only remove directories atomically created by this engine instance.
			if (!isset($this->m_arrayOperationHomes[$strHome]))
			{
				return false;
			}
			// GnuPG backend services terminate when their ephemeral home disappears.
			$bResult = $this->GPG_RemoveOperationTree($strHome);
			if ($bResult)
			{
				unset($this->m_arrayOperationHomes[$strHome]);
			}
			else
			{
				$this->Trace("GPG: private operation directory cleanup failed.");
			}
			return $bResult;
		}

		protected
		function GPG_ModernRun(
			$strHome,
			$arrayParams,
			$strInput,
			$strPassword,
			$bStatusOnStdout,
			&$arrayResult)
		{
			$arrayArguments = array
			(
				"--no-options",
				"--homedir", $strHome,
				"--batch",
				"--no-tty",
				"--pinentry-mode", "loopback",
				"--status-fd"
			);
			if ($bStatusOnStdout)
			{
				$arrayArguments[] = "1";
			}
			else
			{
				$arrayArguments[] = "2";
			}
			$arrayInput = array();
			if ($strPassword !== NULL)
			{
				if (!is_string($strPassword))
				{
					return false;
				}
				if (strpbrk($strPassword, "\r\n\0") !== false)
				{
					return false;
				}
				$arrayArguments[] = "--passphrase-fd";
				$arrayArguments[] = "3";
				$arrayInput[3] = $strPassword."\n";
			}
			foreach ($arrayParams as $strParam)
			{
				$arrayArguments[] = $strParam;
			}
			$arrayResult = ProcessExecute(
				array
				(
					"command" => $this->m_strEnginePath,
					"params" => $arrayArguments,
					"env" => array("GNUPGHOME" => $strHome),
					"stdin" => $strInput,
					"extrainput" => $arrayInput
				)
			);
			$bResult = ($arrayResult !== false);
			if (!$bResult)
			{
				$this->Trace("GPG: process transport failed.");
				return false;
			}
			$this->Trace("GPG: exit code ".$arrayResult["return"]);
			// Only fixed status names are traced, never raw output or status arguments.
			foreach (array("BAD_PASSPHRASE", "DECRYPTION_FAILED", "NO_SECKEY", "NODATA", "FAILURE", "ERROR") as $strStatus)
			{
				if (preg_match('/^\[GNUPG:\] '.$strStatus.'(?: |$)/m', $arrayResult["stderr"]) === 1)
				{
					$this->Trace("GPG: ".$strStatus);
				}
			}
			return $arrayResult["return"] === 0;
		}

		protected
		function GPG_StatusFingerprint($strStatus, $strOperation, &$strFingerprint)
		{
			$strFingerprint = "";
			if ($strOperation == "KEY_CREATED")
			{
				$strPattern = '/^\[GNUPG:\] KEY_CREATED [BPS] ([0-9A-F]{40}|[0-9A-F]{64})(?:[ \r\n]|$)/m';
			}
			elseif ($strOperation == "IMPORT_OK")
			{
				$strPattern = '/^\[GNUPG:\] IMPORT_OK [0-9]+ ([0-9A-F]{40}|[0-9A-F]{64})(?:[ \r\n]|$)/m';
			}
			else
			{
				return false;
			}
			$arrayMatches = array();
			if (preg_match($strPattern, $strStatus, $arrayMatches) !== 1)
			{
				return false;
			}
			$strFingerprint = $arrayMatches[1];
			return true;
		}

		protected
		function GPG_ModernCreateKeyPair(
			$strRealName,
			$strComment,
			$strEmail,
			$strPassword,
			&$strPrivateKey,
			&$strPublicKey)
		{
			$strPrivateKey = "";
			$strPublicKey = "";
			if (!is_string($strPassword))
			{
				return false;
			}
			if ($strPassword == "")
			{
				return false;
			}
			if (strpbrk($strPassword, "\r\n\0") !== false)
			{
				return false;
			}
			// Reuse the legacy key parameters, but carry the passphrase separately.
			if (!$this->GPG_MakeUnattendedKeyGenInput($strRealName, $strComment, $strEmail, "", $strInput))
			{
				return false;
			}
			if (StringLength($strRealName) < 5)
			{
				return false;
			}
			if ($strEmail != "")
			{
				if (!IsValidEmail($strEmail))
				{
					return false;
				}
			}
			$strInput = preg_replace('/^Passphrase: \n/m', "", $strInput);
			if (!$this->GPG_CreateOperationHome($strHome))
			{
				return false;
			}
			$strPrivate = "";
			$strPublic = "";
			$bResult = $this->GPG_ModernRun(
				$strHome, array("--generate-key"), $strInput, $strPassword, true, $arrayResult);
			if ($bResult)
			{
				$bResult = $this->GPG_StatusFingerprint($arrayResult["stdout"], "KEY_CREATED", $strFingerprint);
				if (!$bResult)
				{
					$this->Trace("GPG: KEY_CREATED fingerprint missing.");
				}
			}
			if ($bResult)
			{
				$bResult = $this->GPG_ModernRun(
					$strHome, array("--armor", "--export-secret-keys", $strFingerprint),
					"", $strPassword, false, $arrayResult);
				if ($bResult)
				{
					$strPrivate = $arrayResult["stdout"];
					$bResult = $this->GPG_IsValidPrivateKey($strPrivate);
				}
			}
			if ($bResult)
			{
				$bResult = $this->GPG_ModernRun(
					$strHome, array("--armor", "--export", $strFingerprint),
					"", NULL, false, $arrayResult);
				if ($bResult)
				{
					$strPublic = $arrayResult["stdout"];
					$bResult = $this->GPG_IsValidPublicKey($strPublic);
				}
			}
			if (!$this->GPG_DeleteOperationHome($strHome))
			{
				$bResult = false;
			}
			if (!$bResult)
			{
				return false;
			}
			$strPrivateKey = $strPrivate;
			$strPublicKey = $strPublic;
			return true;
		}

		protected
		function GPG_ModernCrypt($bDecrypt, $strInput, $strKey, $strPassword, &$strOutput)
		{
			$strOutput = "";
			if (!is_string($strInput))
			{
				return false;
			}
			if (!is_string($strKey))
			{
				return false;
			}
			if ($bDecrypt)
			{
				if (!is_string($strPassword))
				{
					return false;
				}
				if (strpbrk($strPassword, "\r\n\0") !== false)
				{
					return false;
				}
				if (!IsStringUTF8($strPassword))
				{
					$strPassword = StringEncodeUTF8($strPassword);
				}
			}
			else
			{
				if (!IsStringUTF8($strInput))
				{
					$strInput = StringEncodeUTF8($strInput);
				}
				// Retain the former echo newline and decryption trimming contract.
				$strInput .= "\n";
			}
			if (!$this->GPG_CreateOperationHome($strHome))
			{
				return false;
			}
			$bResult = $this->GPG_ModernRun(
				$strHome, array("--import"), $strKey, $strPassword, true, $arrayResult);
			if ($bResult)
			{
				$bResult = $this->GPG_StatusFingerprint($arrayResult["stdout"], "IMPORT_OK", $strFingerprint);
				if (!$bResult)
				{
					$this->Trace("GPG: IMPORT_OK fingerprint missing.");
				}
			}
			if ($bResult)
			{
				$arrayParams = array("--decrypt");
				if (!$bDecrypt)
				{
					$arrayParams = array
					(
						"--armor", "--trust-model", "always",
						"--recipient", $strFingerprint, "--encrypt"
					);
				}
				$bResult = $this->GPG_ModernRun(
					$strHome, $arrayParams, $strInput, $strPassword, false, $arrayResult);
			}
			$strResult = "";
			if ($bResult)
			{
				if ($bDecrypt)
				{
					$bResult = preg_match('/^\[GNUPG:\] DECRYPTION_OKAY\r?$/m', $arrayResult["stderr"]) === 1;
					$strResult = chop($arrayResult["stdout"], "\n\r\0");
					if ($strResult == "")
					{
						$bResult = false;
					}
				}
				else
				{
					$strResult = $arrayResult["stdout"];
					$bResult = $this->GPG_IsValidMessage($strResult);
				}
			}
			if (!$this->GPG_DeleteOperationHome($strHome))
			{
				$bResult = false;
			}
			if (!$bResult)
			{
				return false;
			}
			$strOutput = $strResult;
			return true;
		}

		function GPG_ShellExecute(
			$arrayParams,
			$strStdin,
			&$arrayResult)
		{
			return $this->GPG_ProcessExecute($arrayParams, $strStdin, $arrayResult, array());
		}

		protected
		function GPG_ProcessExecute(
			$arrayParams,
			$strStdin,
			&$arrayResult,
			$arrayExtraInput)
		{
			$arrayResult = ProcessExecute(
				array
				(
					"command" => $this->m_strEnginePath,
					"params" => $arrayParams,
					"env" => array("GNUPGHOME" => $this->m_strWorkingDir),
					"stdin" => $strStdin,
					"extrainput" => $arrayExtraInput
				)
			);
			$bResult = ($arrayResult !== false);
			$this->Trace("GPG_ProcessExecute: process completed: ".RenderBool($bResult));
			if (!$bResult)
			{
				return false;
			}
			$this->Trace("GPG_ProcessExecute: exit code: ".$arrayResult["return"]);
			if ($arrayResult["return"] !== 0)
			{
				return false;
			}
			return true;
		}

		protected
		function GPG_MakeFilePathUnattendedKeyGenConfig($strFileNameCore)
		{
			return $this->m_strWorkingDir . $strFileNameCore . "_keygen.cfg";	
		}

		protected		
		function GPG_MakeFilePathPrivateKeyRing($strFileNameCore)
		{
			return $this->m_strWorkingDir . $strFileNameCore . "_secring.gpg";	
		}
		
		protected
		function GPG_MakeFilePathPublicKeyRing($strFileNameCore)
		{
			return $this->m_strWorkingDir . $strFileNameCore . "_pubring.gpg";	
		}
		
		protected
		function GPG_MakeFilePathTrustDB($strFileNameCore)
		{
			return $this->m_strWorkingDir . $strFileNameCore . "_trustdb.gpg";	
		}		


		protected
		function GPG_MakeFilePathImport($strFileNameCore)
		{
			return $this->m_strWorkingDir . $strFileNameCore . "_import.txt";	
		}
		
		protected
		function GPG_MakeFilePathMessage($strFileNameCore)
		{
			return $this->m_strWorkingDir . $strFileNameCore . "_message.txt";	
		}		
		
		protected
		function GPG_DeleteFiles($strFileNameCore)
		{
			$strFilePathPrivateKeyRing = $this->GPG_MakeFilePathPrivateKeyRing($strFileNameCore);
			$strFilePathPublicKeyRing = $this->GPG_MakeFilePathPublicKeyRing($strFileNameCore);
			$strFilePathTrustDB = $this->GPG_MakeFilePathTrustDB($strFileNameCore);
			DeleteFile($strFilePathPrivateKeyRing,true);
			DeleteFile($strFilePathPublicKeyRing,true);
			DeleteFile($strFilePathPublicKeyRing."~",true);
			DeleteFile($strFilePathTrustDB,true);
			if (	IsFile($strFilePathPrivateKeyRing,true)
				|| IsFile($strFilePathPublicKeyRing,true)
				|| IsFile($strFilePathPublicKeyRing."~",true)
				|| IsFile($strFilePathTrustDB,true))
			{
				$this->Trace("GPG_DeleteFiles: One or more files still exist!");
				return false;		
			}
			$this->Trace("GPG_DeleteFiles: Successfully completed.");
			return true;
		}
		
		protected
		function GPG_CreateKeyPair(
				$strFileNameCore,
				$strRealName,
				$strComment,
				$strEmail,
				$strPassword,
				&$strKeyID)
		{
			if (StringLength($strRealName) < 5)
			{
				$this->Trace("GPG_CreateKeyPair: real name must be at least 5 characters long!");
				return false;	
			}
			if ($strEmail != "")
			{
				if (!IsValidEmail($strEmail))
				{
					$this->Trace("GPG_CreateKeyPair: invalid email.");
					return false;	
				}	
			}
			if ($strPassword == "")
			{
				$this->Trace("GPG_CreateKeyPair: Password missing.");
				return false;	
			}
			
			$strInput = "";
			
			$bResult = $this->GPG_MakeUnattendedKeyGenInput(
				$strRealName,
				$strComment,
				$strEmail,
				$strPassword,
				$strInput);
			if ($bResult != true)
			{
				$this->Trace("GPG_CreateKeyPair: GPG_MakeUnattendedKeyGenInput returned false");
				return false;	
			}
			
			
			
			$bResult = $this->GPG_ShellExecute(
				array(
					"--batch",
					"--no-default-keyring",
					$this->m_strRandomSeedFileOption,
					"--keyring",
					$this->GPG_MakeFilePathPublicKeyRing($strFileNameCore),
					"--secret-keyring",
					$this->GPG_MakeFilePathPrivateKeyRing($strFileNameCore),
					"--trustdb",
					$this->GPG_MakeFilePathTrustDB($strFileNameCore),
					"--gen-key"
					),
				$strInput,
				$arrayResult);

			if ($bResult == false)
			{
				$this->Trace("GPG_CreateKeyPair: GPG_ShellExecute returned false.");
				return false;
			}
			
			// "public and secret key created and signed."
			$strOutput = $arrayResult["stderr"];
			$nPos = FindString($strOutput,"gpg: key ");
			if ($nPos == -1)
			{
				$this->Trace("GPG_CreateKeyPair: Key ID not found in shell output.");	
				return false;
			}
			
			$strKeyID = StringSection($strOutput,$nPos+9,8);
			$this->Trace("GPG_CreateKeyPair: key ID extracted."); 
			
			if ($this->GPG_CheckKeyID($strKeyID) != true)
			{
				$this->Trace("GPG_CreateKeyPair: Invalid key id.");	
				return false;	
			}
			$this->Trace("GPG_CreateKeyPair: Sucessfully completed.");	
			return true;
		}
		
		protected
		function GPG_ExportKeyPair(
			$strFileNameCore,
			$strKeyID,
			&$strPrivateKey,
			&$strPublicKey)
		{
			
			
			$bResult = $this->GPG_ShellExecute(
				array(
					"--batch",
					"--armor",
					"--no-default-keyring",
					$this->m_strRandomSeedFileOption,
					"--keyring",
					$this->GPG_MakeFilePathPublicKeyRing($strFileNameCore),
					"--secret-keyring",
					$this->GPG_MakeFilePathPrivateKeyRing($strFileNameCore),
					"--trustdb",
					$this->GPG_MakeFilePathTrustDB($strFileNameCore),
					"--export-secret-key",
					$strKeyID
					),
				"",
				$arrayResult);
				
			if ($bResult != true)
			{
				$this->Trace("GPG_ExportKeyPair: GPG_ShellExecute returned false.");
				return false;	
			}
				
			$strPrivateKeyTemp = $arrayResult["stdout"];
			if ($strPrivateKeyTemp == "")
			{
				$this->Trace("GPG_ExportKeyPair: stdout was empty!.");
				return false;
			}
			if (FindString($strPrivateKeyTemp,"-----BEGIN PGP PRIVATE KEY BLOCK-----") == -1)
			{
				$this->Trace("GPG_ExportKeyPair: \"-----BEGIN PGP PRIVATE KEY BLOCK-----\" not found.");				
				return false;
			}
			if (FindString($strPrivateKeyTemp,"-----END PGP PRIVATE KEY BLOCK-----") == -1)
			{
				$this->Trace("GPG_ExportKeyPair: \"-----END PGP PRIVATE KEY BLOCK-----\" not found.");				
				return false;
			}
			$strPrivateKey = $strPrivateKeyTemp;
			
			$bResult = $this->GPG_ShellExecute(
				array(
					"--batch",
					"--armor",
					"--no-default-keyring",
					$this->m_strRandomSeedFileOption,
					"--keyring",
					$this->GPG_MakeFilePathPublicKeyRing($strFileNameCore),
					"--secret-keyring",
					$this->GPG_MakeFilePathPrivateKeyRing($strFileNameCore),
					"--trustdb",
					$this->GPG_MakeFilePathTrustDB($strFileNameCore),
					"--export",
					$strKeyID
					),
				"",
				$arrayResult);
				
			if ($bResult != true)
			{
				$this->Trace("GPG_ExportKeyPair: GPG_ShellExecute returned false.");
				return false;	
			}
				
			$strPublicKeyTemp = $arrayResult["stdout"]; 
			if ($strPublicKeyTemp == "")
			{
				$this->Trace("GPG_ExportKeyPair: stdout was empty!.");
				return false;
			}
			if (FindString($strPublicKeyTemp,"-----BEGIN PGP PUBLIC KEY BLOCK-----") == -1)
			{
				$this->Trace("GPG_ExportKeyPair: \"-----BEGIN PGP PUBLIC KEY BLOCK-----\" not found.");				
				return false;
			}
			if (FindString($strPublicKeyTemp,"-----END PGP PUBLIC KEY BLOCK-----") == -1)
			{
				$this->Trace("GPG_ExportKeyPair: \"-----END PGP PUBLIC KEY BLOCK-----\" not found.");				
				return false;
			}
			$strPublicKey = $strPublicKeyTemp;

			$this->Trace("GPG_ExportKeyPair: Sucessfully completed.");	
			return true;
		}
		
		protected
		function GPG_ImportKey(
				$strFileNameCore,
				$strKey,
				&$strKeyID)
		{
			$bResult = $this->GPG_ShellExecute(
				array(
					"--batch",
					"--no-default-keyring",
					$this->m_strRandomSeedFileOption,
					"--keyring",
					$this->GPG_MakeFilePathPublicKeyRing($strFileNameCore),
					"--secret-keyring",
					$this->GPG_MakeFilePathPrivateKeyRing($strFileNameCore),
					"--trustdb",
					$this->GPG_MakeFilePathTrustDB($strFileNameCore),
					"--import"
					),
				$strKey,
				$arrayResult);

			if ($bResult != true)
			{
				$this->Trace("GPG_ImportKey: ShellExecute returned false.");
				return false;	
			}
			
			$strOutput = $arrayResult["stderr"];
			
			$nPos = FindString($strOutput,"gpg: key ");
			if ($nPos==-1)
			{
				$this->Trace("GPG_ImportKey: Key ID not found");
				return false;	
			}
			
			$strKeyIDTemp = StringSection($strOutput,$nPos+9,8);
			
			$this->Trace("GPG_ImportKey: key ID extracted.");
			if ($this->GPG_CheckKeyID($strKeyIDTemp) != true)
			{
				$this->Trace("GPG_ImportKey: Invalid key id.");	
				return false;	
			}

			$strKeyID = $strKeyIDTemp;
			
			$this->Trace("GPG_ImportKey: Sucessfully completed.");	
			return true;	
		}
		
		
		protected
		function GPG_MakeUnattendedKeyGenInput(
			$strRealName,
			$strComment,
			$strEmail,
			$strPassword,
			&$strInput)
		{
			$strInput = "";
			foreach (array($strRealName, $strComment, $strEmail, $strPassword) as $strValue)
			{
				if (!is_string($strValue))
				{
					return false;
				}
				if (strpbrk($strValue, "\r\n\0") !== false)
				{
					return false;
				}
			}
			// Preserve legacy key parameters. The batch input pipe is also the
			// legacy GnuPG key-generation passphrase channel; never write it to disk.
			$strInput = "Key-Type: DSA\nKey-Length: 1024\n";
			$strInput .= "Subkey-Type: ELG-E\nSubkey-Length: 1024\n";
			$strInput .= "Name-Real: ".$strRealName."\n";
			if ($strComment != "")
			{
				$strInput .= "Name-Comment: ".$strComment."\n";
			}
			$strInput .= "Name-Email: ".$strEmail."\nExpire-Date: 0\n";
			$strInput .= "Passphrase: ".$strPassword."\n%commit\n";
			return true;
		}

		protected
		function GPG_Encrypt(
			$strFileNameCore,
			$strPayload,
			$strPublicKeyUserID,
			&$strEncryptedPayload)
		{

			// Preserve the encoding conversion previously performed by ShellEscapeArgumentString.
			if (!IsStringUTF8($strPayload))
			{
				$strPayload = StringEncodeUTF8($strPayload);
			}
			$bResult = $this->GPG_ShellExecute(
				array(
					"--batch",
					"--armor",
					"--always-trust",
					"--no-default-keyring",
					$this->m_strRandomSeedFileOption,
					"--keyring",
					$this->GPG_MakeFilePathPublicKeyRing($strFileNameCore),
					"--secret-keyring",
					$this->GPG_MakeFilePathPrivateKeyRing($strFileNameCore),
					"--trustdb",
					$this->GPG_MakeFilePathTrustDB($strFileNameCore),
					"--recipient",
					$strPublicKeyUserID,
					"--encrypt"
					),
				$strPayload."\n",
				$arrayResult);

			if ($bResult != true)
			{
				$this->Trace("GPG_Encrypt: ShellExecute returned false.");
				return false;	
			}
			
			$strOutput = $arrayResult["stdout"];
			
			if ($this->GPG_IsValidMessage($strOutput) != true)
			{
				$this->Trace("GPG_Encrypt: Invalid message block.");
				return false;
			}
			
			$strEncryptedPayload = $strOutput;

			$this->Trace("GPG_Encrypt: Completed successfully");
			return true;
		}
		
		protected
		function GPG_Decrypt(
			$strFileNameCore,
			$strEncryptedPayload,
			$strPrivateKeyID,
			$strPassword,
			&$strPayload)
		{
			
			if (!is_string($strPassword))
			{
				return false;
			}
			if (strpbrk($strPassword, "\r\n\0") !== false)
			{
				return false;
			}
			// Preserve the encoding conversion used by the former shell wrapper.
			if (!IsStringUTF8($strPassword))
			{
				$strPassword = StringEncodeUTF8($strPassword);
			}
			$bResult = $this->GPG_ProcessExecute(
				array(
					"--batch",
					"--no-default-keyring",
					$this->m_strRandomSeedFileOption,
					"--quiet",
					"--passphrase-fd",
					"3",
					"--keyring",
					$this->GPG_MakeFilePathPublicKeyRing($strFileNameCore),
					"--secret-keyring",
					$this->GPG_MakeFilePathPrivateKeyRing($strFileNameCore),
					"--trustdb",
					$this->GPG_MakeFilePathTrustDB($strFileNameCore),
					"--decrypt"
					),
				$strEncryptedPayload,
				$arrayResult,
				array(3 => $strPassword."\n"));

			if ($bResult != true)
			{
				$this->Trace("GPG_Decrypt: ShellExecute returned false.");
				return false;	
			}
			
			//$strOutput = chop($arrayResult["stdout"]);
			$strOutput = chop($arrayResult["stdout"],"\n\r\0");
			//$strOutput = chop($arrayResult["stdout"],"\0");
			
			if ($strOutput == "")
			{
				$this->Trace("GPG_Decrypt: Decrypted message is empty.");
				return false;
			}
			
			$strPayload = $strOutput;

			$this->Trace("GPG_Decrypt: Completed successfully");
			return true;
		}		
		
		protected
		function GPG_CheckKeyID($strKeyID)
		{
			if (StringLength($strKeyID) != 8)
			{
				return false;
			}
			if (StringCheckCharSet($strKeyID,CHARSET_HEX) != true)
			{
				return false;
			}
			return true;
		}
		
		protected
		function GPG_IsValidPublicKey($strPublicKey)
		{
			$nStart = strpos($strPublicKey, "-----BEGIN PGP PUBLIC KEY BLOCK-----");
			$nEnd = strpos($strPublicKey, "-----END PGP PUBLIC KEY BLOCK-----");
			if ($nStart === false)
			{
				return false;
			}
			if ($nEnd === false)
			{
				return false;
			}
			return $nEnd > $nStart;	
		}

		protected
		function GPG_IsValidPrivateKey($strPrivateKey)
		{
			$nStart = strpos($strPrivateKey, "-----BEGIN PGP PRIVATE KEY BLOCK-----");
			$nEnd = strpos($strPrivateKey, "-----END PGP PRIVATE KEY BLOCK-----");
			if ($nStart === false)
			{
				return false;
			}
			if ($nEnd === false)
			{
				return false;
			}
			return $nEnd > $nStart;	
		}
		
		protected
		function GPG_IsValidMessage($strMessage)
		{
			if ($strMessage == "")
			{
				return false;
			}
			
			$nPosStart = FindString($strMessage,"-----BEGIN PGP MESSAGE-----");
			if ($nPosStart == -1)
			{
				return false;	
			}

			$nPosEnd = FindString($strMessage,"-----END PGP MESSAGE-----");
			if ($nPosEnd == -1)
			{
				return false;	
			}
			
			if ($nPosStart > $nPosEnd)
			{
				return false;
			}

			return true;	
		}		
	}
	
