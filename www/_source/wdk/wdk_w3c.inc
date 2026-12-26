<?php


	function w3cGetValidatorURL($strTargetURL)
	{
		$strTargetURL = ReplaceString($strTargetURL,'validate=1','');
		$strTargetURL = StringURLEncode($strTargetURL);
		$strValidatorURL = 'https://validator.w3.org/nu/?doc='.$strTargetURL;
		return $strValidatorURL;
		
	}

	function w3cInterpretResponse($strResponse)
	{
		if ($strResponse == false)
		{
			return 'UNDEFINED';
		}
		if (FindString($strResponse,'503 Service Unavailable') != -1)
		{
			return 'UNDEFINED';
		}
		if (FindString($strResponse,'The document validates') == -1)
		{
			return 'FAILED';
		}
		if (FindString($strResponse,'There were errors') != -1)
		{
			return 'FAILED';
		}
		return 'PASSED';
	}



	function w3cValidateURL($strURL)
	{
		$strValidatorURL = w3cGetValidatorURL($strURL);
		$strOutput = HttpRequest(
			array
			(
				"url" => $strValidatorURL,
				"timeout" => 15,
				"headers" => array('User-Agent' => 'Mozilla/5.0 (Windows NT 6.3; Win64; x64; Trident/7.0; rv:11.0) like Gecko'),
				"headersinoutput" => false,
				"verifytls" => true
			));

		return w3cInterpretResponse($strOutput);
	}
	

