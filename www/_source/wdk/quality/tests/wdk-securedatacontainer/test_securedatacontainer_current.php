<?php

	require_once(GetWDKDir()."wdk_securedatacontainer.inc");

	class CSecureDataCurrentTestObject
	{
		public static $nWakeups = 0;

		function __wakeup()
		{
			self::$nWakeups++;
		}
	}

	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct("Secure data current format and validation");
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

		private function CheckRejected($strInput,$strDescription,$strPassword = "123")
		{
			$sdc = new CSecureDataContainer();
			$sdc->SetValue("stale","old");
			$sdc->SetAlgorithm("stale");
			$this->Check($sdc->UnserializeDecrypt($strInput,$strPassword) === false,$strDescription);
			$this->Check($sdc->GetDataArray() === array(),$strDescription." clears data");
			$this->Check($sdc->GetHeaderArray() === array(),$strDescription." clears header");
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
			$this->Check(CSecureDataContainer::HasEnvelopePrefix($strEnvelope),"current envelope prefix");
			$this->Check(!$sdc->IsLegacy(),"current writer state");
			$this->Check($sdc->UnserializeDecrypt($strEnvelope,"123"),"current format round-trip");
			$this->Check($sdc->GetDataArray() === $arrayData,"current format preserves values and types");
			$this->Check($strEnvelope !== $sdc->SerializeEncrypt("123"),"fresh salt and nonce on every write");
			$this->Check($sdc->UnserializeDecrypt($strEnvelope,"wrong") === false,"wrong password rejected");
			$this->Check($sdc->GetDataArray() === array(),"wrong password clears data");
			$sdc->SetDataArray($arrayData);
			$strBound = $sdc->SerializeEncrypt("123","session-A");
			$this->Check($sdc->UnserializeDecrypt($strBound,"123","session-A"),"matching context");
			$this->Check($sdc->UnserializeDecrypt($strBound,"123","session-B") === false,"different context rejected");
			$arrayPasswords = array("empty" => "","Unicode" => "p".chr(195).chr(164)."ssword","binary with NUL" => "binary\0password");

			foreach ($arrayPasswords as $strPasswordName => $strPassword)
			{
				$sdc->SetDataArray($arrayData);
				$strEncoded = $sdc->SerializeEncrypt($strPassword);
				$this->Check($sdc->UnserializeDecrypt($strEncoded,$strPassword),"password bytes preserved: ".$strPasswordName);
			}

			$arrayHeader = JsonDecode(base64_decode(substr($strEnvelope,strlen(CSecureDataContainer::FORMAT_PREFIX))));
			// Independently verify the documented wire protocol: authentication
			// bytes contain binary lengths/values and no JSON serialization.
			$strSalt = base64_decode($arrayHeader["salt"]);
			$strNonce = base64_decode($arrayHeader["initvector"]);
			$strAdditionalData = "WDKSDC:\0\0\0\0\x11xchacha20poly1305";
			$strAdditionalData .= "\0\0\0\x15argon2id13-2-67108864";
			$strAdditionalData .= "\0\0\0\x10".$strSalt."\0\0\0\x18".$strNonce."\0\0\0\0";
			$strKey = sodium_crypto_pwhash(32,"123",$strSalt,2,67108864,SODIUM_CRYPTO_PWHASH_ALG_ARGON2ID13);
			$strPlaintext = sodium_crypto_aead_xchacha20poly1305_ietf_decrypt(base64_decode($arrayHeader["payload"]),$strAdditionalData,$strNonce,$strKey);
			$this->Check(SecureDataDecode($strPlaintext) === $arrayData,"writer uses fixed binary authentication bytes");
			sodium_memzero($strKey);
			$strJSON = base64_decode(substr($strEnvelope,strlen(CSecureDataContainer::FORMAT_PREFIX)));
			$this->CheckRejected("WDKSDC:".base64_encode('{"algorithm":"xchacha20poly1305",'.substr(ltrim($strJSON),1)),"duplicate header member");
			$this->CheckRejected("WDKSDC:".base64_encode(str_replace('"payload"','"salt"',$strJSON)),"duplicate header member replacing required member");
			$arrayModifiedFields = array("salt","initvector","payload");

			foreach ($arrayModifiedFields as $strField)
			{
				$arrayChanged = $arrayHeader;
				$strBytes = base64_decode($arrayChanged[$strField]);
				$strBytes[0] = chr(ord($strBytes[0]) ^ 1);
				$arrayChanged[$strField] = base64_encode($strBytes);
				$this->CheckRejected(CSecureDataContainer::FORMAT_PREFIX.base64_encode(JsonEncode($arrayChanged)),"modified ".$strField);
			}
			$arrayInvalidFields = array("algorithm" => "rijndael-256","hashmethod" => "sha1","extra" => "field");

			foreach ($arrayInvalidFields as $strField => $vValue)
			{
				$arrayChanged = $arrayHeader;
				$arrayChanged[$strField] = $vValue;
				$this->CheckRejected(CSecureDataContainer::FORMAT_PREFIX.base64_encode(JsonEncode($arrayChanged)),"invalid header ".$strField);
			}
			$strLegacyFixture = 'YTo0OntzOjk6ImFsZ29yaXRobSI7czoxMjoicmlqbmRhZWwtMTI4IjtzOjEwOiJoYXNobWV0aG9kIjtzOjQ6InNoYTEiO3M6MTA6ImluaXR2ZWN0b3IiO3M6MjQ6Ik1ERXlNelExTmpjNE9XRmlZMlJsWmc9PSI7czo3OiJwYXlsb2FkIjtzOjIxNjoieW5ERHhjQ3V0TWJlMENGekdSZ3lQT2tpWkZtWmFSemtsZ2RkenVRbXlGdWphQ2E5VnpFaUFqK3hNU2dVWXpxYnlLSXhnVDF3NUFXV0dlWm16QlpRRHFZN1VFZ3oyeTVmOTFtM3FzZDl5ejV5WlJ5VGUxazkyQUJRNVJEN21TNW1vUnRORHpVOGV1dXVreXZFZDVlWGkxeTRVc0FsL2NNMFhvRDg5cTJOejRXNno3dzBSM25mSFZ4WFQydVRSQmo0REM2ZEx3ZnRoVGJqVDZuVEt6RWxCUT09Ijt9';
			$this->CheckRejected(CSecureDataContainer::FORMAT_PREFIX.$strLegacyFixture,"current format never falls back to legacy","fixture-password");
			$this->CheckRejected("UNKNOWN:invalid","unknown envelope prefix");
			$this->CheckRejected("%%%","invalid base64");
			$this->CheckRejected("","empty input");
			$this->CheckRejected(array(),"non-string input");
			$this->Check(SecureDataDecode('["a",[[["s","eA=="],["n"]],[["s","eA=="],["n"]]]]') === false,"duplicate JSON keys");
			$this->Check(SecureDataDecode('["a",[[["i","0"],[true,"eA=="]]]]') === false,"non-string type tag");
			$this->Check(SecureDataDecode('["a",{}]') === false,"object in JSON schema");
			$this->Check(SecureDataEncode(array(new CSecureDataCurrentTestObject())) === false,"objects cannot be written");
			$arrayDeep = array();
			for ($nDepth = 0; $nDepth < 70; $nDepth++)
			{
				$arrayDeep = array($arrayDeep);
			}
			$this->Check(SecureDataEncode($arrayDeep) === false,"write depth bounded");
			$arraySpecial = SecureDataDecode(SecureDataEncode(array(INF,-INF,NAN,-0.0)));
			$this->Check(is_infinite($arraySpecial[0]),"positive infinity preserved");
			$this->Check($arraySpecial[1] === -INF,"negative infinity preserved");
			$this->Check(is_nan($arraySpecial[2]),"NaN preserved");
			$this->Check(pack("E",$arraySpecial[3]) === pack("E",-0.0),"negative zero preserved");
		}
	}
