<?php

	require_once(GetWDKDir()."wdk_unittest_encryption-asymmetric.inc");

	class CTest extends CEncryptAsymmetricUnitTest
	{


		function Check($bResult, $strLabel)
		{
			if (!$bResult)
			{
				$this->Trace($strLabel);
				$this->SetResult(false);
			}
			return $bResult;
		}

		function OnTest()
		{
			parent::OnTest();
			$this->SetResult(true);
			$strPassword = "wdk ' \" \$ ; & | ( ) ".chr(96)." \xc3\xa4";
			if (!$this->Check(
				$this->m_aee->CreateKeyPair(
					"WDK Pipe Test", "Pipe regression", "wdk@example.com",
					$strPassword, $strPrivateKey, $strPublicKey),
				"Key generation failed."))
			{
				return;
			}
			$strPayload = str_repeat("WDK pipe roundtrip\n", 16384)."END";
			if (!$this->Check(
				$this->m_aee->Encrypt($strPayload, $strPublicKey, $strEncrypted),
				"Public-key import or encryption failed."))
			{
				return;
			}
			$this->Check(
				$this->m_aee->Decrypt($strEncrypted, $strPrivateKey, $strPassword, $strOutput),
				"Private-key import or decryption failed.");
			$this->Check($strOutput === $strPayload, "Roundtrip payload differs.");

			$strOutput = "must be cleared";
			$this->Check(
				$this->m_aee->Decrypt($strEncrypted, $strPrivateKey, "wrong-password", $strOutput) === false,
				"Wrong passphrase was accepted.");
			$this->Check($strOutput === "", "Failure exposed decrypted output.");

			$strTrace = $this->m_aee->GetTraceLog();
			foreach (array($strPassword, $strPrivateKey, $strPayload, $strEncrypted) as $strSecret)
			{
				$this->Check(strpos($strTrace, $strSecret) === false, "Sensitive data appeared in tracing.");
			}
		}
	}