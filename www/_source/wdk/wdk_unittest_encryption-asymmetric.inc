<?php
	
	require_once(GetWDKDir()."wdk_unittest.inc");
	require_once(GetWDKDir()."wdk_encryption-asymmetric.inc");
		
	class CEncryptAsymmetricUnitTest extends CUnitTest
	{
		public $m_aee;
		private $m_strWorkingDir = "";
		private $m_strPrivateKey = "";
		private $m_strPublicKey = "";

		function __construct()
		{
			$this->m_aee = NULL;
			parent::__construct("WDK Asymmetric Encryption and Decryption");
		}

		function OnInit()
		{
			parent::OnInit();
			$this->SetActive(false);
			if (CheckSafeMode())
			{
				$this->Trace("GnuPG tests require process execution.");
				return false;
			}
			if (GetGpgPath() == "")
			{
				$this->Trace("GnuPG tests require GetGpgPath() to be configured.");
				return false;
			}

			// Create a private, per-test home; never depend on an existing .gnupg.
			// Use PHP's temporary directory if the configured location is unavailable.
			foreach (array(GetTempDir(), sys_get_temp_dir()) as $strBaseDir)
			{
				if ($strBaseDir == "")
				{
					continue;
				}
				if (!IsDirectory(rtrim($strBaseDir, "/")."/"))
				{
					continue;
				}
				$strCandidate = rtrim($strBaseDir, "/\\")."/wdk-gpg-test-".MakeNumericToken(20);
				$ea = new CErrorAmnesty();
				$ea->Start();
				$bCreated = mkdir($strCandidate, 0700);
				$ea->End();
				if ($bCreated)
				{
					$this->m_strWorkingDir = $strCandidate."/";
					break;
				}
			}
			if ($this->m_strWorkingDir == "")
			{
				$this->Trace("Cannot create a private GnuPG test directory in either configured or PHP temporary storage.");
				return false;
			}
			$this->m_aee = new CAsymmetricEncryptionEngineGPG(
				GetGpgPath(),
				$this->m_strWorkingDir);
			if (!$this->m_aee->SelfTest())
			{
				$this->Trace("Engine self-test failed.");
				$this->Trace($this->m_aee->GetTraceLog());
				return false;
			}
			$this->SetActive(true);
			return true;
		}

		function TestCase_EncryptAsymmetric(
			$strPayload)
		{
			$this->Trace("");
			$this->Trace("TestCase_EncryptAsymmetric");
			$this->Trace("Payload:");
			$this->Trace("\"$strPayload\"");


			$strRealName = "John Connor";
			$strComment = "Test";
			$strEmail = "john.connor@example.com";
			$strPassword = "1";

			$strPrivateKey = "";
			$strPublicKey = "";
			
			//$this->Trace("Original Payload: \"$strPayload\"");
			//$this->Trace("Chopped Payload: \"".chop($strPayload)."\"");
			//$this->Trace("Escaped Payload: \"".escapeshellarg($strPayload)."\"");
			//$this->Trace("Escaped Payload: \"".ShellEscapeArgumentString($strPayload)."\"");
			
			$bResult = true;
			if ($this->m_strPrivateKey == "")
			{
				$bResult = $this->m_aee->CreateKeyPair(
					$strRealName,
					$strComment,
					$strEmail,
					$strPassword,
					$this->m_strPrivateKey,
					$this->m_strPublicKey);
			}
			$strPrivateKey = $this->m_strPrivateKey;
			$strPublicKey = $this->m_strPublicKey;
			if ($bResult == false)
			{
				$this->Trace("Creating the key pair failed!");
				$this->SetResult(false);
				$this->Trace("Testcase FAILED!");	
				return;
			}
			if ($strPrivateKey == "")
			{
				$this->Trace("strPrivateKey is empty!");
				$this->SetResult(false);
				$this->Trace("Testcase FAILED!");	
				return;	
			}
			if ($strPublicKey == "")
			{
				$this->Trace("strPublicKey is empty!");
				$this->SetResult(false);
				$this->Trace("Testcase FAILED!");	
				return;	
			}

/*			
			$this->Trace("PrivateKey:");
			$this->Trace($strPrivateKey);
			$this->Trace("PublicKey:");
			$this->Trace($strPublicKey);
*/ 
			
			$strEncryptedPayload = "";
			$bResult = $this->m_aee->Encrypt(
				$strPayload,
				$strPublicKey,
				$strEncryptedPayload);

			$this->Trace("Encrypt returned ".RenderBool($bResult));
			if ($bResult == false)
			{
				$this->Trace("Encryption failed!");
				$this->SetResult(false);
				$this->Trace("Testcase FAILED!");	
				return;	
			}
			if ($strEncryptedPayload == "")
			{
				$this->Trace("strEncryptedPayload is empty!");
				$this->SetResult(false);
				$this->Trace("Testcase FAILED!");	
				return;	
			}
			
/*
			$this->Trace("EncryptedPayload:");
			$this->Trace($strEncryptedPayload);			
*/

			$strDecryptedMessage = "";
			$bResult = $this->m_aee->Decrypt(
				$strEncryptedPayload,
				$strPrivateKey,
				$strPassword,
				$strDecryptedPayload);

			$this->Trace("Decrypt returned ".RenderBool($bResult));
			if ($bResult == false)
			{
				$this->Trace("Decryption failed!");
				$this->SetResult(false);
				$this->Trace("Testcase FAILED!");	
				return;	
			}
			$this->Trace("Decrypted Payload:");
			$this->Trace("\"$strDecryptedPayload\"");
			
			if ($strDecryptedPayload != $strPayload)
			{
				$this->Trace("strDecryptedPayload does not match strPayload");
				$this->SetResult(false);
				$this->Trace("Testcase FAILED!");
				return;	
			}


			$this->Trace("Testcase PASSED!");
			$this->Trace("");
		}

		function RemoveTestDirectory($strDirectory)
		{
			$arrayFiles = ReadDirectory($strDirectory);
			if (!is_array($arrayFiles))
			{
				return false;
			}
			$bResult = true;
			foreach ($arrayFiles as $strName)
			{
				if ($strName == ".")
				{
					continue;
				}
				if ($strName == "..")
				{
					continue;
				}
				$strPath = rtrim($strDirectory, "/")."/".rtrim($strName, "/");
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
						if (!$this->RemoveTestDirectory($strPath."/"))
						{
							$bResult = false;
						}
					}
					else
					{
						// DeleteFile also handles GnuPG socket files.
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

		function OnCleanup()
		{
			parent::OnCleanup();
			if (is_object($this->m_aee))
			{
				if ($this->GetResult() == false)
				{
					$this->Trace($this->m_aee->GetTraceLog());
				}
				elseif ($this->GetVerbose())
				{
					$this->Trace($this->m_aee->GetTraceLog());
				}
			}
			// This path is assigned only after this test successfully creates it.
			if ($this->m_strWorkingDir != "")
			{
				if (!$this->RemoveTestDirectory($this->m_strWorkingDir))
				{
					$this->Trace("Could not remove the private GnuPG test directory.");
					return false;
				}
				$this->m_strWorkingDir = "";
			}
			return true;
		}
	}