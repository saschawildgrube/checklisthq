<?php

	require_once(GetWDKDir()."wdk_securedatacontainer.inc");

	class CSecureDataLegacyTestObject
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
			parent::__construct("Secure data legacy read compatibility and validation");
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

		private function MakeLegacy($strInner,$strAlgorithm = "rijndael-256",$strHash = "bcrypt7",$bOmitHash = false)
		{
			$strIV = substr(str_repeat("0123456789abcdef",2),0,GetSymmetricBlockSize($strAlgorithm));
			$arrayHeader = array
			(
				"algorithm" => $strAlgorithm,
				"initvector" => base64_encode($strIV),
				"payload" => base64_encode(Encrypt(base64_encode($strInner),"123",$strIV,$strAlgorithm,$strHash))
			);
			if (!$bOmitHash)
			{
				$arrayHeader["hashmethod"] = $strHash;
			}
			return base64_encode(serialize($arrayHeader));
		}

		private function CheckRejected($strInput,$strDescription)
		{
			$sdc = new CSecureDataContainer();
			$sdc->SetValue("stale","old");
			$sdc->SetAlgorithm("stale");
			$this->Check($sdc->UnserializeDecrypt($strInput,"123") === false,$strDescription);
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
			// Fixed inputs from the unchanged Legacy writer; no user data.
			$arrayFixtures = array
			(
				'rijndael-128/sha1' => 'YTo0OntzOjk6ImFsZ29yaXRobSI7czoxMjoicmlqbmRhZWwtMTI4IjtzOjEwOiJoYXNobWV0aG9kIjtzOjQ6InNoYTEiO3M6MTA6ImluaXR2ZWN0b3IiO3M6MjQ6Ik1ERXlNelExTmpjNE9XRmlZMlJsWmc9PSI7czo3OiJwYXlsb2FkIjtzOjIxNjoieW5ERHhjQ3V0TWJlMENGekdSZ3lQT2tpWkZtWmFSemtsZ2RkenVRbXlGdWphQ2E5VnpFaUFqK3hNU2dVWXpxYnlLSXhnVDF3NUFXV0dlWm16QlpRRHFZN1VFZ3oyeTVmOTFtM3FzZDl5ejV5WlJ5VGUxazkyQUJRNVJEN21TNW1vUnRORHpVOGV1dXVreXZFZDVlWGkxeTRVc0FsL2NNMFhvRDg5cTJOejRXNno3dzBSM25mSFZ4WFQydVRSQmo0REM2ZEx3ZnRoVGJqVDZuVEt6RWxCUT09Ijt9',
				'rijndael-128/bcrypt7' => 'YTo0OntzOjk6ImFsZ29yaXRobSI7czoxMjoicmlqbmRhZWwtMTI4IjtzOjEwOiJoYXNobWV0aG9kIjtzOjc6ImJjcnlwdDciO3M6MTA6ImluaXR2ZWN0b3IiO3M6MjQ6Ik1ERXlNelExTmpjNE9XRmlZMlJsWmc9PSI7czo3OiJwYXlsb2FkIjtzOjIxNjoiVXVwNit0UzJ6dDg3YnA0OXIwM0hBRzN4MVJnSmdQMHBvOU9yQjdTM09CeVZxaHlKdUpnRmNqZDlETU5aN2t1ZUdSd2JOOGdhZmNGS29zeVBKZVJnR25kV2VzYzhwaHJXRS9JWkZ4a3BKT25Rd0xDeERDR0RpTEtqVURQQnBydmNRaVhPMGJTRW1ITVZ6V29vZDlzLytEOWp1VFkyMDczY0VnV1Nud053U3ViTE9sQnhYcnZLMC8rZWxOTlVXL0tYWWs5c2JuOUJ0VzM1UGk1cGdCTTh5dz09Ijt9',
				'rijndael-128/bcrypt12' => 'YTo0OntzOjk6ImFsZ29yaXRobSI7czoxMjoicmlqbmRhZWwtMTI4IjtzOjEwOiJoYXNobWV0aG9kIjtzOjg6ImJjcnlwdDEyIjtzOjEwOiJpbml0dmVjdG9yIjtzOjI0OiJNREV5TXpRMU5qYzRPV0ZpWTJSbFpnPT0iO3M6NzoicGF5bG9hZCI7czoyMTY6Ilo1NlVlTGhOOVMyeWhnWnh2L0JOVk5DblVSRnV3Umpvekd0MU1PZW9yMzdzY05pdVJzcFZqUnBxREdKTjZacWpMSFh1Zk9nT1FsYm5Cd3B1WElWcUJiZUI3dUtDempEQ211eDZzN3JidStlZTJ0UThFZkFyMk5yN0pYYnlhQTFWV3crSHRRZlBEa08rSDFMWmk1RkkxcDQ5TTdqUkxDVW5IS1lNRG9EZWV1R1lud0VucnkrMGdTb1lvMlBXOXBYcktPcWhkVk5DT2JMcVd1MUVGS3J0N2c9PSI7fQ==',
				'rijndael-192/sha1' => 'YTo0OntzOjk6ImFsZ29yaXRobSI7czoxMjoicmlqbmRhZWwtMTkyIjtzOjEwOiJoYXNobWV0aG9kIjtzOjQ6InNoYTEiO3M6MTA6ImluaXR2ZWN0b3IiO3M6MzI6Ik1ERXlNelExTmpjNE9XRmlZMlJsWmpBeE1qTTBOVFkzIjtzOjc6InBheWxvYWQiO3M6MjI0OiJCWUo5UndFYXFlZnZqY0NmNURjaTRpUmlobUFmdWdSY3V2NjMydHU0aHMzaFBQKytNVkR3S0QxOFdKSk5pL0YxRnFzRHJpV0Z0U2gwVmJ2dFNzaUVLRGFhNVRUY29zU1NZVTZsdXVoZk1pZWRVZ0h1T0RBTHJXTXVkSGJRNUM0Vkx4bnI4WHdHR2JFWnlBNDlDWUpPVnFXWUZwYzVyRk5hTXkyT3hSUFg1MFRYTTJlTHdZdzNpTkFkNVFTMXJ3VlFwRjZvOUlaUjJFMGZJQnhtOXlwQ0tHNDVNbEZoaE9ONSI7fQ==',
				'rijndael-192/bcrypt7' => 'YTo0OntzOjk6ImFsZ29yaXRobSI7czoxMjoicmlqbmRhZWwtMTkyIjtzOjEwOiJoYXNobWV0aG9kIjtzOjc6ImJjcnlwdDciO3M6MTA6ImluaXR2ZWN0b3IiO3M6MzI6Ik1ERXlNelExTmpjNE9XRmlZMlJsWmpBeE1qTTBOVFkzIjtzOjc6InBheWxvYWQiO3M6MjI0OiJZaXdWSzhMMUJDNHhsK3cxaTM2UlkxcUhXSHZ0clgvVVUwTldGUlZpOFVmZ2FwbjdyU093Q29LTEhhYUpPUzJ1dTRab2M0MjJzZWlWQmUxdUFRUUxDdWdUUlAzcUEwVlNMRm1DVDQ2eVZEcmMrQUJIS3laVFo0b29wdG1YRmkvdE5RaFpXeXZ4V3YwRGNoUUJET3ozOUpMVmNuakZ2enVYVkhNVXQvM1pScEVKa3Y0ZE1QNHhsNmVOblUzSGdRc1pMTW9lQjRnZ1VRQnNwSnFLVDdmVmM1LzF3UGVHRUtZOCI7fQ==',
				'rijndael-192/bcrypt12' => 'YTo0OntzOjk6ImFsZ29yaXRobSI7czoxMjoicmlqbmRhZWwtMTkyIjtzOjEwOiJoYXNobWV0aG9kIjtzOjg6ImJjcnlwdDEyIjtzOjEwOiJpbml0dmVjdG9yIjtzOjMyOiJNREV5TXpRMU5qYzRPV0ZpWTJSbFpqQXhNak0wTlRZMyI7czo3OiJwYXlsb2FkIjtzOjIyNDoiYkxZQkZnZzJ5aGFFQ3gzd2Y2ZmpLZ2d3T1FhR0RhN3ZTT1NJVVNlYTQ4T0RxNU5vd1VuVm9BR1RCTUxxU1dGUXU4YUhtUDRkYXJRTkJ4cG53blZlclZKQmc2V0hjVWtMcG13WnZadFVGaElJSGNiK2ZPMWNsYkN3QWovMGpGajRCSGtOV2hKajI0Ulg0RDNUblRZUkR6SXRUMUcxOWRlalgyVUdPUUZSZ0pLMHZSaGM5c0lmTU5qWmZSYUhKbUlZeUZLSGg3dDc1OW9iZHVPcGRIWEphTUtGVEVtSTB0SmEiO30=',
				'rijndael-256/sha1' => 'YTo0OntzOjk6ImFsZ29yaXRobSI7czoxMjoicmlqbmRhZWwtMjU2IjtzOjEwOiJoYXNobWV0aG9kIjtzOjQ6InNoYTEiO3M6MTA6ImluaXR2ZWN0b3IiO3M6NDQ6Ik1ERXlNelExTmpjNE9XRmlZMlJsWmpBeE1qTTBOVFkzT0RsaFltTmtaV1k9IjtzOjc6InBheWxvYWQiO3M6MjE2OiJmNGozSzQwZStNanY0MERZWGlINlFadml1LzFteFdVVm8wdTFJU1Y4OTVvSitsUVpNcmlEWlpTLzFOQXdhMkxiQlFKZkxBdlJSc3ExTWF2d2pxOFppT0NaWG45UjhvaVV5NVg5VHJxUjVRcWFCWVIyZG9IZXMxRFVqcjlRY2N5YWtqdDZXVVlmWEJQazExUHU2azFoa0NFVDVmdDd0dnhQL3ZnRFVld25lK29MdUUySU8zSzJjY0VZSkNqdE1JK29wUkwxeCtETWgyMjBQNFRVQU5oL1hBPT0iO30=',
				'rijndael-256/bcrypt7' => 'YTo0OntzOjk6ImFsZ29yaXRobSI7czoxMjoicmlqbmRhZWwtMjU2IjtzOjEwOiJoYXNobWV0aG9kIjtzOjc6ImJjcnlwdDciO3M6MTA6ImluaXR2ZWN0b3IiO3M6NDQ6Ik1ERXlNelExTmpjNE9XRmlZMlJsWmpBeE1qTTBOVFkzT0RsaFltTmtaV1k9IjtzOjc6InBheWxvYWQiO3M6MjE2OiJjUkpleVo3T2s2RTVBYzJZMEhYQ0Z2SEkwQUlaM0FLc0hhbTZFTXU4czBLdXFDb0VtVlVKaVpWVmhQejlaZS9FaWR0bU5XUDZ3aUR5TEtRa0VGRVFkQkFlRjArejBJVEhxRlZHTEd6Q1R4d1A2THg3b0l2VFpjaG11MXVVM043cHNLS2F0M3pRUFMzZkVydWIzcU5vQUVzam03UjhHNWNwZlhWbm1CMVVYbW1LOW5yRk1pTFQrV1dtTEdvU0UvSmJITVFvazZkM1VYenJma3FVbjBuYlJ3PT0iO30=',
				'rijndael-256/bcrypt12' => 'YTo0OntzOjk6ImFsZ29yaXRobSI7czoxMjoicmlqbmRhZWwtMjU2IjtzOjEwOiJoYXNobWV0aG9kIjtzOjg6ImJjcnlwdDEyIjtzOjEwOiJpbml0dmVjdG9yIjtzOjQ0OiJNREV5TXpRMU5qYzRPV0ZpWTJSbFpqQXhNak0wTlRZM09EbGhZbU5rWldZPSI7czo3OiJwYXlsb2FkIjtzOjIxNjoibHVUdDJEY1ZRVjJPdmRVcTFaUjN6ZzBlbnFwM253anYzRzVSQk9VS2x2REF5Q0ZZNEFXQ0JjT25TL0tYdGJiV2xoK1dzbjhxSVJ5aHBSN3lTZlFBSVhmdk9YVHVnTEQ5ZmhzWHZ1V0V6R1JGRytKZU81UXRQZm9JZVVDMjJ5SEJsOWIxeTRGMXoxd0dRcVBWclpyendqcmltODJ5SllZdkRucmVySUtjOVFVVXBZaWQzbDk2cnpVeG12SFJRL2RrQVg5OXU0TmFrRWtMUjlKUmZIVi8yZz09Ijt9',
			);
			$this->Check(is_array($arrayFixtures),"original-writer fixtures loaded");
			$arrayExpected = array("fixture" => "original writer", "bytes" => "\0\xff\0", "mixed" => array(5 => true, "05" => 1.0, -1 => null));
			foreach ($arrayFixtures as $strName => $strFixture)
			{
				$sdc = new CSecureDataContainer();
				$this->Check($sdc->UnserializeDecrypt($strFixture,"fixture-password"),"original-writer fixture ".$strName);
				$this->Check($sdc->GetDataArray() === $arrayExpected,"original-writer values ".$strName);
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
			$arrayAlgorithms = array("rijndael-128","rijndael-192","rijndael-256");
			$arrayHashes = array("sha1","bcrypt7","bcrypt12");

			foreach ($arrayAlgorithms as $strAlgorithm)
			{
				foreach ($arrayHashes as $strHash)
				{
					$this->Trace("Testing legacy read and migration: ".$strAlgorithm." / ".$strHash);
					$strLegacy = $this->MakeLegacy(serialize($arrayData),$strAlgorithm,$strHash);
					$sdc = new CSecureDataContainer();
					$this->Check($sdc->UnserializeDecrypt($strLegacy,"123"),$strAlgorithm." / ".$strHash." legacy read");
					$this->Check($sdc->GetDataArray() === $arrayData,"legacy types preserved");
					$this->Check($sdc->IsLegacy(),"Legacy format");
					$strNew = $sdc->SerializeEncrypt("123");
					$this->Check(strpos($strNew,"WDKSDC:") === 0,"WDKSDC prefix");
					$this->Check(!$sdc->IsLegacy(),"save clears Legacy state");
					$this->Check(array_keys($sdc->GetHeaderArray()) === array("algorithm","hashmethod","salt","initvector","payload"),"envelope fields");
					$this->Check(CSecureDataContainer::HasEnvelopePrefix($strNew),"legacy read followed by normal write");
					$sdc2 = new CSecureDataContainer();
					$this->Check($sdc2->UnserializeDecrypt($strNew,"123"),"normal reload");
					$this->Check($sdc2->GetDataArray() === $arrayData,"normal preserves migrated values");
				}
			}
			$sdc = new CSecureDataContainer();
			$this->Check($sdc->UnserializeDecrypt($this->MakeLegacy(serialize($arrayData),"rijndael-256","sha1",true),"123"),"missing legacy hash defaults to sha1");
			$this->Check($sdc->UnserializeDecrypt($this->MakeLegacy(serialize(array())),"123"),"empty legacy array");
			$this->CheckRejected(base64_encode('a:0:{}trailing'),"trailing serialized bytes");
			$this->CheckRejected(base64_encode(serialize(new CSecureDataLegacyTestObject())),"outer object");
			$this->CheckRejected($this->MakeLegacy(serialize(array("object" => new CSecureDataLegacyTestObject()))),"inner object");
			$this->Check(CSecureDataLegacyTestObject::$nWakeups === 0,"no object callbacks invoked");
			$this->Check(SecureDataDecodeLegacy('a:1:{i:0;R:1;}') === false,"legacy references rejected");
			$this->Check(SecureDataDecodeLegacy('a:1:{i:0;s:999:"x";}') === false,"invalid legacy length");
			$this->Check(SecureDataDecodeLegacy('a:2:{i:0;N;i:0;N;}') === false,"duplicate legacy keys");
			$arrayDeep = array();
			for ($nDepth = 0; $nDepth < 70; $nDepth++)
			{
				$arrayDeep = array($arrayDeep);
			}
			$this->Check(SecureDataDecodeLegacy(serialize($arrayDeep)) === false,"legacy depth bounded");
		}
	}
