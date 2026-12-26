<?php

	require_once("wdk_datacontainer.inc");
	require_once("wdk_encryption-symmetric.inc");
	require_once("wdk_securedataformat.inc");

	class CSecureDataContainer extends CDataContainer
	{
		private $m_arrayHeader;
		private $m_bLegacy = false;
		const FORMAT_PREFIX = "WDKSDC:";
		
		function __construct()
		{
			$this->m_arrayHeader = array();
			$this->m_bLegacy = false;
			parent::__construct();
		}
		
		function SetHashMethod($strHashMethod)
		{
			ArraySetValue($this->m_arrayHeader,$strHashMethod,"hashmethod");
		}
		function GetHashMethod()
		{
			return ArrayGetValue($this->m_arrayHeader,"hashmethod");
		}		
		
		function SetAlgorithm($strAlgorithm)
		{
			ArraySetValue($this->m_arrayHeader,$strAlgorithm,"algorithm");
		}
		function GetAlgorithm()
		{
			return ArrayGetValue($this->m_arrayHeader,"algorithm");
		}
		
		function SetInitVector($iv)
		{
			ArraySetValue($this->m_arrayHeader,base64_encode($iv),"initvector");
		}
		function GetInitVector()
		{
			return base64_decode(ArrayGetValue($this->m_arrayHeader,"initvector"));
		}
		
		function GetHeaderArray()
		{
			return $this->m_arrayHeader;	
		}
		

		
		static function IsSupported()
		{
			foreach (array("sodium_crypto_pwhash","sodium_crypto_aead_xchacha20poly1305_ietf_encrypt","sodium_crypto_aead_xchacha20poly1305_ietf_decrypt","sodium_memzero","random_bytes") as $strFunction)
			{
				if (!function_exists($strFunction))
				{
					return false;
				}
			}
			return defined("SODIUM_CRYPTO_PWHASH_ALG_ARGON2ID13");
		}

		static function HasEnvelopePrefix($strSerialized)
		{
			if (!is_string($strSerialized))
			{
				return false;
			}
			return substr($strSerialized,0,strlen(self::FORMAT_PREFIX)) === self::FORMAT_PREFIX;
		}

		function IsLegacy()
		{
			return $this->m_bLegacy;
		}

		// Fixed KDF costs cannot be increased by an input envelope.
		private function DeriveKey($strPassword,$strSalt)
		{
			// Sodium permits empty passwords but emits a warning. Preserve the old
			// API, restoring error reporting even if allocation fails in Sodium.
			$ea = new CErrorAmnesty();
			$ea->Start();
			$strKey = false;
			try
			{
				$strKey = sodium_crypto_pwhash(32,$strPassword,$strSalt,2,67108864,SODIUM_CRYPTO_PWHASH_ALG_ARGON2ID13);
			}
			catch (\Throwable $exception)
			{
				$strKey = false;
			}
			$ea->End();
			return $strKey;
		}

		private function MakeAdditionalData($arrayHeader,$strContext)
		{
			// The authentication protocol is independent of every JSON renderer.
			// Fixed field order, binary salt/nonce and length-prefixed byte strings.
			$strData = self::FORMAT_PREFIX."\0";
			foreach (array($arrayHeader["algorithm"],$arrayHeader["hashmethod"],base64_decode($arrayHeader["salt"]),base64_decode($arrayHeader["initvector"]),$strContext) as $strValue)
			{
				$strData .= pack("N",strlen($strValue)).$strValue;
			}
			return $strData;
		}

		private function MakeLegacyAdditionalData($arrayHeader,$strContext)
		{
			// Read-only compatibility with the two historical authentication byte
			// layouts. Freeze their bytes here; never call a JSON renderer for AAD.
			$arrayFields = array();
			foreach (array("algorithm","hashmethod","salt","initvector") as $strField)
			{
				// These validated values contain only fixed identifiers or Base64.
				$strValue = str_replace("/","\\/",$arrayHeader[$strField]);
				$arrayFields[] = '"'.$strField.'":"'.$strValue.'"';
			}
			$strCompact = "{".implode(",",$arrayFields)."}";
			$strPretty = "{\n    ".str_replace('":','": ',implode(",\n    ",$arrayFields))."\n}";
			return array(self::FORMAT_PREFIX.$strCompact."\0".$strContext,self::FORMAT_PREFIX.$strPretty."\0".$strContext);
		}

		function SerializeEncrypt($strPassword,$strContext = "")
		{
			if (!self::IsSupported())
			{
				return false;
			}
			if (!is_string($strPassword))
			{
				return false;
			}
			if (!is_string($strContext))
			{
				return false;
			}
			$strPlaintext = SecureDataEncode($this->GetDataArray());
			if ($strPlaintext === false)
			{
				return false;
			}
			// random_bytes and Sodium can throw on entropy/allocation failures.
			// Keep the established false-on-failure API at this library boundary.
			try
			{
				$strSalt = random_bytes(16);
				$strNonce = random_bytes(24);
				$arrayHeader = array
				(
					"algorithm" => "xchacha20poly1305",
					"hashmethod" => "argon2id13-2-67108864",
					"salt" => base64_encode($strSalt),
					"initvector" => base64_encode($strNonce)
				);
				$strKey = $this->DeriveKey($strPassword,$strSalt);
				if ($strKey === false)
				{
					return false;
				}
				$strEncrypted = sodium_crypto_aead_xchacha20poly1305_ietf_encrypt(
					$strPlaintext,$this->MakeAdditionalData($arrayHeader,$strContext),$strNonce,$strKey);
				sodium_memzero($strKey);
			}
			catch (\Throwable $exception)
			{
				return false;
			}
			$arrayHeader["payload"] = base64_encode($strEncrypted);
			$this->m_bLegacy = false;
			$this->m_arrayHeader = $arrayHeader;
			// Outer Base64 keeps the envelope safe in existing URL/session transports.
			return self::FORMAT_PREFIX.base64_encode(JsonEncode($arrayHeader));
		}

		function UnserializeDecrypt($strSerialized,$strPassword,$strContext = "")
		{
			$this->SetDataArray(array());
			$this->m_arrayHeader = array();
			$this->m_bLegacy = false;
			if (!is_string($strSerialized))
			{
				return false;
			}
			if (!is_string($strPassword))
			{
				return false;
			}
			if (!is_string($strContext))
			{
				return false;
			}
			if (strlen($strSerialized) > SECUREDATA_MAX_BYTES * 4)
			{
				return false;
			}
			if (self::HasEnvelopePrefix($strSerialized))
			{
				// Never retry a failed normal read as Legacy.
				return $this->ReadEnvelope($strSerialized,$strPassword,$strContext);
			}
			return $this->ReadLegacy($strSerialized,$strPassword);
		}

		private function ReadEnvelope($strSerialized,$strPassword,$strContext)
		{
			if (!self::IsSupported())
			{
				return false;
			}
			$strJSON = SecureDataDecodeBase64(substr($strSerialized,strlen(self::FORMAT_PREFIX)));
			if ($strJSON === false)
			{
				return false;
			}
			// The fixed five-field envelope contains no nested containers. Check
			// this before JSON decoding can allocate an attacker-sized tree.
			if (substr_count($strJSON,",") !== 4)
			{
				return false;
			}
			if (substr_count($strJSON,"{") !== 1)
			{
				return false;
			}
			if (strpos($strJSON,"[") !== false)
			{
				return false;
			}
			$arrayHeader = JsonDecode($strJSON);
			if (!is_array($arrayHeader))
			{
				return false;
			}
			// Five syntactic members and exactly these five distinct keys reject
			// duplicates/extra fields without imposing whitespace or member order.
			$arrayFields = array("algorithm","hashmethod","salt","initvector","payload");
			if (count($arrayHeader) !== count($arrayFields))
			{
				return false;
			}
			foreach ($arrayFields as $strField)
			{
				if (!isset($arrayHeader[$strField]))
				{
					return false;
				}
				if (!is_string($arrayHeader[$strField]))
				{
					return false;
				}
			}
			if ($arrayHeader["algorithm"] !== "xchacha20poly1305")
			{
				return false;
			}
			if ($arrayHeader["hashmethod"] !== "argon2id13-2-67108864")
			{
				return false;
			}
			$strSalt = SecureDataDecodeBase64($arrayHeader["salt"]);
			$strNonce = SecureDataDecodeBase64($arrayHeader["initvector"]);
			$strEncrypted = SecureDataDecodeBase64($arrayHeader["payload"]);
			foreach (array($strSalt,$strNonce,$strEncrypted) as $strPart)
			{
				if ($strPart === false)
				{
					return false;
				}
			}
			if (strlen($strSalt) !== 16)
			{
				return false;
			}
			if (strlen($strNonce) !== 24)
			{
				return false;
			}
			if (strlen($strEncrypted) < 16)
			{
				return false;
			}
			if (strlen($strEncrypted) > SECUREDATA_MAX_BYTES + 16)
			{
				return false;
			}
			try
			{
				$strKey = $this->DeriveKey($strPassword,$strSalt);
				if ($strKey === false)
				{
					return false;
				}
				$strPlaintext = sodium_crypto_aead_xchacha20poly1305_ietf_decrypt(
					$strEncrypted,$this->MakeAdditionalData($arrayHeader,$strContext),$strNonce,$strKey);
				if ($strPlaintext === false)
				{
					foreach ($this->MakeLegacyAdditionalData($arrayHeader,$strContext) as $strAdditionalData)
					{
						$strPlaintext = sodium_crypto_aead_xchacha20poly1305_ietf_decrypt($strEncrypted,$strAdditionalData,$strNonce,$strKey);
						if ($strPlaintext !== false)
						{
							break;
						}
					}
				}
				sodium_memzero($strKey);
			}
			catch (\Throwable $exception)
			{
				return false;
			}
			if ($strPlaintext === false)
			{
				return false;
			}
			$arrayData = SecureDataDecode($strPlaintext);
			if ($arrayData === false)
			{
				return false;
			}
			$this->SetDataArray($arrayData);
			$this->m_arrayHeader = $arrayHeader;
			return true;
		}

		private function ReadLegacy($strSerialized,$strPassword)
		{
			$arrayHeader = SecureDataDecodeLegacy(SecureDataDecodeBase64($strSerialized));
			if ($arrayHeader === false)
			{
				return false;
			}
			foreach ($arrayHeader as $strKey => $vValue)
			{
				if (!in_array($strKey,array("algorithm","hashmethod","initvector","payload"),true))
				{
					return false;
				}
				if (!is_string($vValue))
				{
					return false;
				}
			}
			foreach (array("algorithm","initvector","payload") as $strKey)
			{
				if (!isset($arrayHeader[$strKey]))
				{
					return false;
				}
			}
			if (!isset($arrayHeader["hashmethod"]))
			{
				$arrayHeader["hashmethod"] = "sha1";
			}
			if ($arrayHeader["hashmethod"] === "")
			{
				$arrayHeader["hashmethod"] = "sha1";
			}
			if (!in_array($arrayHeader["hashmethod"],array("sha1","bcrypt7","bcrypt12"),true))
			{
				return false;
			}
			$nBlockSize = GetSymmetricBlockSize($arrayHeader["algorithm"]);
			if ($nBlockSize === false)
			{
				return false;
			}
			$strIV = SecureDataDecodeBase64($arrayHeader["initvector"]);
			$strEncrypted = SecureDataDecodeBase64($arrayHeader["payload"]);
			if ($strIV === false)
			{
				return false;
			}
			if ($strEncrypted === false)
			{
				return false;
			}
			if (strlen($strIV) !== $nBlockSize)
			{
				return false;
			}
			if ($strEncrypted === "")
			{
				return false;
			}
			if (strlen($strEncrypted) % $nBlockSize !== 0)
			{
				return false;
			}
			$strPlaintext = Decrypt($strEncrypted,$strPassword,$strIV,$arrayHeader["algorithm"],$arrayHeader["hashmethod"]);
			$arrayData = SecureDataDecodeLegacy(SecureDataDecodeBase64($strPlaintext));
			if ($arrayData === false)
			{
				return false;
			}
			// Ensure every accepted legacy value can be stored in the new schema.
			if (SecureDataEncode($arrayData) === false)
			{
				return false;
			}
			$this->m_bLegacy = true;
			$this->SetDataArray($arrayData);
			$this->m_arrayHeader = $arrayHeader;
			return true;
		}
	}



