<?php

	require_once(GetWDKDir()."wdk_website_dynamic_encryption.inc");

	class CSecureDataTestWebSite extends CEncryptionDynamicWebSite
	{
		function __construct($strSessionID = "test-session")
		{
			// Exercise the real transport methods without starting a website/request.
			$this->SetTestProperty("CEncryptionDynamicWebSite","m_sdc",new CSecureDataContainer());
			$this->SetTestProperty("CEncryptionDynamicWebSite","m_strSecretPayloadKey","");
			$this->SetTestProperty("CWebSite","m_arrayVars",array());
			$this->SetTestProperty("CWebSite","m_nSessionMode",SESSION_MODE_SERVER_COOKIE);
			$this->SetTestProperty("CWebSite","m_strSessionID",$strSessionID);
			$this->SetTestProperty("CDynamicWebSite","m_strSessionOwnerID","test-owner");
		}

		function SetTestProperty($strClass,$strName,$vValue)
		{
			$property = new ReflectionProperty($strClass,$strName);
			if (PHP_VERSION_ID < 80100)
			{
				$property->setAccessible(true);
			}
			$property->setValue($this,$vValue);
		}

		function GetTestKey()
		{
			$property = new ReflectionProperty("CEncryptionDynamicWebSite","m_strSecretPayloadKey");
			if (PHP_VERSION_ID < 80100)
			{
				$property->setAccessible(true);
			}
			return $property->getValue($this);
		}

		function Trace($vValue)
		{
		}
	}

	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct("Secure data website session compatibility");
		}

		private function Check($bResult,$strDescription)
		{
			if (!$bResult)
			{
				$this->Trace("FAILED: ".$strDescription);
				$this->SetResult(false);
			}
		}

		function OnTest()
		{
			parent::OnTest();
			$this->SetResult(true);
			$strIV = str_repeat("i",32);
			$strLegacy = base64_encode(serialize(array
			(
				"algorithm" => "rijndael-256",
				"hashmethod" => "bcrypt7",
				"initvector" => base64_encode($strIV),
				"payload" => base64_encode(Encrypt(base64_encode(serialize(array("payload" => "old-secret"))),"1",$strIV,"rijndael-256","bcrypt7"))
			)));
			$arraySlices = StringSlice($strLegacy,2);
			$website = new CSecureDataTestWebSite();
			$website->SetVar("secretpayload",$arraySlices[0]);
			$website->SetVar("secretpayload_session",$arraySlices[1]);
			$this->Check($website->LoadSecretPayload() === "old-secret","existing session loads without sign-out");
			$strNew = StringGlue(array($website->GetVar("secretpayload"),$website->GetVar("secretpayload_session")));
			$this->Check(CSecureDataContainer::HasEnvelopePrefix($strNew),"existing session upgraded to normal");
			$this->Check(strlen(base64_decode($website->GetTestKey())) === 32,"server session key created");
			$this->Check($website->GetVar("secretpayload_key") === "","key is not a public variable");
			$this->Check($website->LoadSecretPayload() === "old-secret","normal session reloads");
			// Earlier compact and pretty JSON contexts remain readable, including
			// spaces, commas and escaped quotes inside the identifiers themselves.
			foreach (array('["owner, \\"quoted\\"","session with spaces"]',"[\n    \"owner, \\\"quoted\\\"\",\n    \"session with spaces\"\n]") as $strLegacyContext)
			{
				$old = new CSecureDataContainer();
				$old->SetValue("authenticated old session","payload");
				$strOld = $old->SerializeEncrypt($website->GetTestKey(),"website-secretpayload:".$strLegacyContext);
				$arrayOldSlices = StringSlice($strOld,2);
				$oldWebsite = new CSecureDataTestWebSite("session with spaces");
				$oldWebsite->SetTestProperty("CDynamicWebSite","m_strSessionOwnerID",'owner, "quoted"');
				$oldWebsite->SetTestProperty("CEncryptionDynamicWebSite","m_strSecretPayloadKey",$website->GetTestKey());
				$oldWebsite->SetVar("secretpayload",$arrayOldSlices[0]);
				$oldWebsite->SetVar("secretpayload_session",$arrayOldSlices[1]);
				$this->Check($oldWebsite->LoadSecretPayload() === "authenticated old session","Legacy JSON session context remains readable");
				$this->Check($oldWebsite->StoreSecretPayload("saved session"),"Legacy context saves normally");
				$this->Check($oldWebsite->LoadSecretPayload() === "saved session","binary session context preserves identifier bytes");
			}
			$sdc = new CSecureDataContainer();
			$this->Check($sdc->UnserializeDecrypt($strNew,"1") === false,"normal session no longer uses fixed password");

			$next = new CSecureDataTestWebSite();
			$next->SetVar("secretpayload",$website->GetVar("secretpayload"));
			$next->SetVar("secretpayload_session",$website->GetVar("secretpayload_session"));
			$next->SetVar("secretpayload_key",$website->GetTestKey());
			$this->Check($next->LoadSecretPayload() === false,"request variable cannot supply the key");
			$next->SetTestProperty("CEncryptionDynamicWebSite","m_strSecretPayloadKey",$website->GetTestKey());
			$this->Check($next->LoadSecretPayload() === "old-secret","next request with server key works");
			$next->SetTestProperty("CWebSite","m_strSessionID","different-session");
			$this->Check($next->LoadSecretPayload() === false,"envelope bound to session");

			$this->Check($website->StoreSecretPayload(array()) === false,"invalid write rejected");
			$this->Check($website->LoadSecretPayload() === "old-secret","failed write preserves old slices");
			$this->Check($website->StoreSecretPayload("new-secret"),"normal store succeeds");
			$this->Check($website->LoadSecretPayload() === "new-secret","normal store reloads");
			$this->Check($website->StoreSecretPayload(""),"clear succeeds");
			$this->Check($website->LoadSecretPayload() === false,"clear removes payload");
			$this->Check($website->GetTestKey() === "","clear removes server key");
			$website->SetVar("secretpayload",array("invalid"));
			$this->Check($website->LoadSecretPayload() === false,"array transport rejected");
		}
	}
