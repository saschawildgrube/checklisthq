<?php

	require_once("wdk_website_dynamic.inc");
	require_once("wdk_securedatacontainer.inc");
	
	

   abstract class CEncryptionDynamicWebSite extends CDynamicWebSite
	{
		private $m_sdc;
		private $m_strSecretPayloadKey;
	
		function __construct(
			$strRootURL,
			$strSourceDir,
			$strWWWDir,
			$arrayMeta,
			$arrayConfig,
			$arrayParams,
			$strSessionOwnerID,
			$arrayObfuscationItems = array()
			)
		{
			$this->m_sdc = new CSecureDataContainer();
			$this->m_strSecretPayloadKey = "";
			
			parent::__construct(
				$strRootURL,
				$strSourceDir,
				$strWWWDir,
				$arrayMeta,
				$arrayConfig,
				$arrayParams,
				$strSessionOwnerID,
				$arrayObfuscationItems);
		}
		
	
		function OnInit()
		{
			$this->LoadSecretPayload();
			return parent::OnInit();
		}
		

		
		function LoadSecretPayload()
		{
			$this->m_sdc->SetDataArray(array());
			$arraySlices = array();
			$arraySlices[0] = $this->GetVar("secretpayload");
			$arraySlices[1] = $this->GetVar("secretpayload_session");
			foreach ($arraySlices as $strSlice)
			{
				if (!is_string($strSlice))
				{
					return false;
				}
				if (strlen($strSlice) > SECUREDATA_MAX_BYTES * 2)
				{
					return false;
				}
			}
			
			if ($arraySlices[0] == "")
			{
				$this->Trace("LoadSecretPayload: secretpayload is empty");
				return false;	
			}
			if ($arraySlices[1] == "")
			{
				$this->Trace("LoadSecretPayload: secretpayload_session is empty");				
				return false;
			}
			
			$strGlued = StringGlue($arraySlices);
			if ($strGlued == "")
			{
				return false;	
			}
			
			$strPassword = "1"; // Read-only compatibility with existing Legacy sessions.
			if (CSecureDataContainer::HasEnvelopePrefix($strGlued))
			{
				$strPassword = $this->m_strSecretPayloadKey;
				if ($strPassword === "")
				{
					return false;
				}
			}
			$bResult = $this->m_sdc->UnserializeDecrypt($strGlued,$strPassword,$this->GetSecretPayloadContext());
			if (!$bResult)
			{
				// Earlier authenticated sessions also used JSON for their context.
				// Both historical layouts remain read-only compatibility paths.
				if (CSecureDataContainer::HasEnvelopePrefix($strGlued))
				{
					foreach ($this->GetLegacySecretPayloadContexts() as $strContext)
					{
						$bResult = $this->m_sdc->UnserializeDecrypt($strGlued,$strPassword,$strContext);
						if ($bResult)
						{
							break;
						}
					}
				}
			}
			if (!$bResult)
			{
				$this->Trace("LoadSecretPayload: Failed to decrypt payload");
				return false;	
			}

			$strSecretPayload = $this->m_sdc->GetValue("payload");
			if (!is_string($strSecretPayload))
			{
				$this->m_sdc->SetDataArray(array());
				return false;
			}
			if ($this->m_sdc->IsLegacy())
			{
				// Upgrade the two transport slices on the next normal session write.
				// A failed write leaves the old slices intact.
				$this->StoreSecretPayload($strSecretPayload);
			}
			return $strSecretPayload;
		}

		private function GetSecretPayloadContext()
		{
			$strContext = "website-secretpayload:\0";
			foreach (array($this->GetSessionOwnerID(),$this->GetSessionID()) as $strValue)
			{
				$strContext .= pack("N",strlen($strValue)).$strValue;
			}
			return $strContext;
		}

		private function GetLegacySecretPayloadContexts()
		{
			$arrayValues = array();
			foreach (array($this->GetSessionOwnerID(),$this->GetSessionID()) as $strValue)
			{
				// Encode each scalar via WDK, discarding only surrounding whitespace
				// and the single-element array brackets, never whitespace in strings.
				$arrayValues[] = trim(substr(trim(JsonEncode(array($strValue))),1,-1));
			}
			return array
			(
				"website-secretpayload:[".implode(",",$arrayValues)."]",
				"website-secretpayload:[\n    ".implode(",\n    ",$arrayValues)."\n]"
			);
		}

		function OnSessionRead($strSessionID, &$arrayData)
		{
			$this->m_strSecretPayloadKey = "";
			$bResult = parent::OnSessionRead($strSessionID,$arrayData);
			if ($bResult === true)
			{
				if (IsSessionModeServer($this->GetSessionMode()))
				{
					$strKey = ArrayGetValue($arrayData,"secretpayload_key");
					$strDecoded = SecureDataDecodeBase64($strKey);
					if (is_string($strDecoded))
					{
						if (strlen($strDecoded) === 32)
						{
							$this->m_strSecretPayloadKey = $strKey;
						}
					}
				}
			}
			// Never merge the key into public variables or take it from a request.
			$arrayData = ArrayRemoveKey($arrayData,"secretpayload_key");
			return $bResult;
		}

		function StoreSecretPayload($strSecretPayload)
		{
			$this->Trace("StoreSecretPayload");
			if (!is_string($strSecretPayload))
			{
				return false;
			}
			if ($strSecretPayload == "")
			{
				$this->SetVar("secretpayload","");
				$this->SetVar("secretpayload_session","");
				$this->m_sdc->SetDataArray(array());
				$this->m_strSecretPayloadKey = "";
				return true;
			}
			if (!IsSessionModeServer($this->GetSessionMode()))
			{
				return false;
			}
			if (!CSecureDataContainer::IsSupported())
			{
				return false;
			}
			$strKey = $this->m_strSecretPayloadKey;
			if ($strKey === "")
			{
				// random_bytes can throw if secure entropy is unavailable.
				try
				{
					$strKey = base64_encode(random_bytes(32));
				}
				catch (\Throwable $exception)
				{
					return false;
				}
			}
			$sdc = new CSecureDataContainer();
			$sdc->SetValue($strSecretPayload,"payload");
			
			$strSerialized = $sdc->SerializeEncrypt($strKey,$this->GetSecretPayloadContext());
			if ($strSerialized === false)
			{
				return false;
			}
			
			$arraySlices = StringSlice($strSerialized,2);
			
			$this->SetVar("secretpayload",$arraySlices[0]);
			$this->SetVar("secretpayload_session",$arraySlices[1]);
			$this->m_strSecretPayloadKey = $strKey;
			$this->m_sdc = $sdc;
			return true;
		}

		function GetSessionAwareArrayVars()
		{
			$arrayVarsSession = parent::GetSessionAwareArrayVars();
			$strSecretPayload = $this->GetVar("secretpayload");
			if ($strSecretPayload != "")
			{
				$arrayVarsSession["secretpayload"] = $strSecretPayload;
			}
	   	return $arrayVarsSession;
		}

		function OnSessionWrite($strSessionID, $arrayData)
		{
			$this->Trace("OnSessionWrite");
			$arrayData = ArrayRemoveKey($arrayData,"secretpayload");
			$arrayData = ArrayRemoveKey($arrayData,"secretpayload_key");
			if (IsSessionModeServer($this->GetSessionMode()))
			{
				if ($this->m_strSecretPayloadKey !== "")
				{
					$arrayData["secretpayload_key"] = $this->m_strSecretPayloadKey;
				}
			}
			return parent::OnSessionWrite($strSessionID, $arrayData);
		}
	
		function OnUserLogin($strUserName,$strAuthenticationPayload)	
		{
			if (!CSecureDataContainer::IsSupported())
			{
				return "";
			}
			$strUserID = parent::OnUserLogin($strUserName,$strAuthenticationPayload);
			if ($strUserID != "")
			{
				if (!$this->StoreSecretPayload($strAuthenticationPayload))
				{
					$this->OnUserLogout();
					return "";
				}
			}
			return $strUserID;
		}
		
		function OnUserLogout()
		{
			$this->StoreSecretPayload("");
			return parent::OnUserLogout();
		}			
		
		function OnUserChangePassword($strOldPassword,$strNewPassword)
		{
			$bResult = parent::OnUserChangePassword($strOldPassword,$strNewPassword);
			if ($bResult == false)
			{
				return false;
			}			
			return $this->StoreSecretPayload($strNewPassword);
		}
	}

