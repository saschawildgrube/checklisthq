<?php

	require_once(GetWDKDir()."wdk_securedatacontainer.inc");

	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct("Secure data current JSON transport compatibility");
		}

		private function Check($bResult,$strDescription)
		{
			if ($bResult)
			{
				$this->Trace("PASSED: ".$strDescription);
			}
			else
			{
				$this->Trace("FAILED: ".$strDescription);
				$this->SetResult(false);
			}
		}

		private function CheckJSONFormatting($arrayHeader,$arrayData,$strContext = "")
		{
			// Self-contained transport renderings, independent of JsonEncode flags.
			$arrayOrders = array("original" => $arrayHeader,"reversed" => array_reverse($arrayHeader,true));
			$arrayWhitespace = array("compact" => "","spaces and LF" => "\n    ","tabs and CRLF" => "\r\n\t \t");

			foreach ($arrayOrders as $strOrder => $arrayOrdered)
			{
				foreach ($arrayWhitespace as $strWhitespaceName => $strWhitespace)
				{
					$this->Trace("Testing JSON transport: ".$strOrder." field order, ".$strWhitespaceName);
					$arrayFields = array();
					foreach ($arrayOrdered as $strField => $strValue)
					{
						$arrayFields[] = '"'.$strField.'"'.$strWhitespace.':'.$strWhitespace.'"'.$strValue.'"';
					}
					$strJSON = $strWhitespace."{".$strWhitespace.implode(",".$strWhitespace,$arrayFields).$strWhitespace."}".$strWhitespace;
					$strEnvelope = CSecureDataContainer::FORMAT_PREFIX.base64_encode($strJSON);
					$sdc = new CSecureDataContainer();
					$this->Check($sdc->UnserializeDecrypt($strEnvelope,"123",$strContext),"JSON whitespace and field order do not affect authentication");
					$this->Check($sdc->GetDataArray() === $arrayData,"reformatted envelope preserves values");
				}
			}

			// Save and reload once per payload after checking every transport variant.
			$strStored = $sdc->SerializeEncrypt("123",$strContext);
			$this->Check($sdc->UnserializeDecrypt($strStored,"123",$strContext),"reformatted current-format data saves and reloads");
			$this->Check($sdc->GetDataArray() === $arrayData,"saved envelope preserves values");
		}

		function OnTest()
		{
			parent::OnTest();
			$this->SetResult(true);
			$this->Check(CSecureDataContainer::IsSupported(),"Sodium is required for normal writes");
			if (!CSecureDataContainer::IsSupported())
			{
				return;
			}
			$arrayData = array
			(
				"key1" => "value1",
				"binary\0key" => "\0\xff\xfe\0",
				"unicode" => "Gr".chr(195).chr(188).chr(195).chr(159)."e",
				"nested" => array(7 => "seven", "07" => "string key", -2 => null),
				"int" => PHP_INT_MAX,
				"min" => PHP_INT_MIN,
				"float" => 1.0,
				"negativezero" => -0.0,
				"bool" => false,
				"empty" => array()
			);
			$sdc = new CSecureDataContainer();
			$sdc->SetDataArray($arrayData);
			$strEnvelope = $sdc->SerializeEncrypt("123");
			$arrayHeader = JsonDecode(base64_decode(substr($strEnvelope,strlen(CSecureDataContainer::FORMAT_PREFIX))));
			// Build the independently formatted plaintext using the documented
			// binary authentication bytes, independent of JSON serialization.
			$strSalt = base64_decode($arrayHeader["salt"]);
			$strNonce = base64_decode($arrayHeader["initvector"]);
			$strAdditionalData = "WDKSDC:\0\0\0\0\x11xchacha20poly1305";
			$strAdditionalData .= "\0\0\0\x15argon2id13-2-67108864";
			$strAdditionalData .= "\0\0\0\x10".$strSalt."\0\0\0\x18".$strNonce."\0\0\0\0";
			$strKey = sodium_crypto_pwhash(32,"123",$strSalt,2,67108864,SODIUM_CRYPTO_PWHASH_ALG_ARGON2ID13);
			// Independently written plaintext can also use arbitrary JSON whitespace.
			$arrayFormatted = $arrayHeader;
			$arrayFormatted["payload"] = base64_encode(sodium_crypto_aead_xchacha20poly1305_ietf_encrypt("[\r\n\t\"a\", [ ]]",$strAdditionalData,$strNonce,$strKey));
			sodium_memzero($strKey);
			$this->CheckJSONFormatting($arrayFormatted,array());
			$this->CheckJSONFormatting($arrayHeader,$arrayData);
		}
	}
