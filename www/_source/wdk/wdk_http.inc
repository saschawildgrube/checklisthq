<?php

	// Positional arguments after $vParamsOrUrl are deprecated; retained for existing callers.
	function HttpRequest(
		$vParamsOrUrl,
		$vParams = null,
		$strMode = "get",
		$nTimeOutSeconds = 60,
		$arrayCookies = array(),
		$arrayHeaders = array(),
		$bHeadersInOutput = false,
		$bVerifyTLS = true)
	{
		$bOptions = is_array($vParamsOrUrl);
		$strBody = "";
		if ($bOptions)
		{
			if (func_num_args() != 1)
			{
				return false;
			}
			$arrayOptions = HttpRequestOptions($vParamsOrUrl);
			if ($arrayOptions === false)
			{
				return false;
			}
			$strURL = $arrayOptions["url"];
			$strBody = $arrayOptions["body"];
			$strMode = $arrayOptions["mode"];
			$nTimeOutSeconds = $arrayOptions["timeout"];
			$arrayCookies = $arrayOptions["cookies"];
			$arrayHeaders = $arrayOptions["headers"];
			$bHeadersInOutput = $arrayOptions["headersinoutput"];
			$bVerifyTLS = $arrayOptions["verifytls"];
		}
		else
		{
			$strURL = $vParamsOrUrl;
			if (!is_string($strURL))
			{
				return false;
			}
			if (!IsValidURL($strURL))
			{
				return false;
			}
			if (!is_string($strMode))
			{
				return false;
			}
			$strMode = StringLowerCase($strMode);
			$bHeadersInOutput = GetBoolValue($bHeadersInOutput);
			$bVerifyTLS = GetBoolValue($bVerifyTLS);
			if ($strMode == "get")
			{
				// Legacy GET ignores non-array parameters.
				if (is_array($vParams))
				{
					$strURL = MakeURL($strURL,$vParams,false);
				}
			}
			else if ($strMode == "post")
			{
				if (is_array($vParams))
				{
					$strBody = MakeURLParameters($vParams);
				}
				else
				{
					$strBody = GetStringValue($vParams);
				}
			}
			else
			{
				return false;
			}
			if (!is_array($arrayCookies))
			{
				$arrayCookies = array();
			}
			$arrayCookies = MakeURLParameters($arrayCookies,";");
			if (!is_array($arrayHeaders))
			{
				$arrayHeaders = array();
			}
			$arrayHeaderLines = array();
			foreach ($arrayHeaders as $strName => $strValue)
			{
				$arrayHeaderLines[] = $strName.": ".$strValue;
			}
			$arrayHeaders = $arrayHeaderLines;
		}

		if (!function_exists("curl_init"))
		{
			return false;
		}
		$ch = curl_init($strURL);
		if ($ch === false)
		{
			return false;
		}
		$arrayCurlOptions = array
		(
			CURLOPT_TIMEOUT => $nTimeOutSeconds,
			CURLOPT_RETURNTRANSFER => true,
			CURLOPT_HEADER => $bHeadersInOutput,
			// HTTP errors are responses, not transport failures. Preserve their bodies.
			CURLOPT_FAILONERROR => false,
			CURLOPT_SSL_VERIFYPEER => $bVerifyTLS,
			CURLOPT_SSL_VERIFYHOST => 0
		);
		if ($bVerifyTLS)
		{
			$arrayCurlOptions[CURLOPT_SSL_VERIFYHOST] = 2;
		}
		if ($strMode == "post")
		{
			$arrayCurlOptions[CURLOPT_POST] = true;
			$arrayCurlOptions[CURLOPT_POSTFIELDS] = $strBody;
		}
		else if ($strMode == "patch")
		{
			$arrayCurlOptions[CURLOPT_CUSTOMREQUEST] = "PATCH";
			$arrayCurlOptions[CURLOPT_POSTFIELDS] = $strBody;
		}
		if ($arrayCookies != "")
		{
			$arrayCurlOptions[CURLOPT_COOKIE] = $arrayCookies;
		}
		$arrayHeaderLines = array();
		foreach ($arrayHeaders as $strLine)
		{
			if (StringLowerCase(substr($strLine,0,16)) == "accept-encoding:")
			{
				$arrayCurlOptions[CURLOPT_ENCODING] = StringTrim(substr($strLine,16));
			}
			else
			{
				$arrayHeaderLines[] = $strLine;
			}
		}
		$arrayCurlOptions[CURLOPT_HTTPHEADER] = $arrayHeaderLines;
		if (!curl_setopt_array($ch,$arrayCurlOptions))
		{
			curl_close($ch);
			return false;
		}
		$strOutput = curl_exec($ch);
		$nError = curl_errno($ch);
		curl_close($ch);
		if ($nError != 0)
		{
			return false;
		}
		return $strOutput;
	}

	// Internal normalization shared with the regression tests. No network activity.
	function HttpRequestOptions($arrayInput)
	{
		if (!is_array($arrayInput))
		{
			return false;
		}
		$arrayOptions = array
		(
			"url" => "",
			"body" => "",
			"params" => "",
			"mode" => "get",
			"timeout" => 60,
			"cookies" => "",
			"headers" => array(),
			"headersinoutput" => false,
			"verifytls" => true
		);
		foreach ($arrayInput as $strName => $vValue)
		{
			if (!ArrayKeyExists($arrayOptions,$strName))
			{
				return false;
			}
			$arrayOptions[$strName] = $vValue;
		}
		foreach (array("url","mode") as $strName)
		{
			if (!is_string($arrayOptions[$strName]))
			{
				return false;
			}
		}
		$strURL = $arrayOptions["url"];
		if (RegExpMatch($strURL,'/[\x00-\x20\x7f]/'))
		{
			return false;
		}
		if (!IsValidURL($strURL))
		{
			return false;
		}
		if (!RegExpMatch($strURL,"~^https?://~i"))
		{
			return false;
		}
		$arrayOptions["mode"] = StringLowerCase($arrayOptions["mode"]);
		if (!in_array($arrayOptions["mode"],array("get","post","patch"),true))
		{
			return false;
		}
		if (ArrayKeyExists($arrayInput,"body"))
		{
			if ($arrayOptions["mode"] == "get")
			{
				return false;
			}
		}
		if (!is_int($arrayOptions["timeout"]))
		{
			return false;
		}
		if ($arrayOptions["timeout"] < 0)
		{
			return false;
		}
		foreach (array("headersinoutput","verifytls") as $strName)
		{
			if (!is_bool($arrayOptions[$strName]))
			{
				return false;
			}
		}
		foreach (array("params","body","cookies") as $strName)
		{
			$vValue = $arrayOptions[$strName];
			if (is_array($vValue))
			{
				foreach ($vValue as $vItem)
				{
					if (!is_scalar($vItem))
					{
						if ($vItem !== null)
						{
							return false;
						}
					}
				}
				$strDelimiter = "&";
				if ($strName == "cookies")
				{
					$strDelimiter = ";";
				}
				$vValue = MakeURLParameters($vValue,$strDelimiter);
			}
			if (!is_string($vValue))
			{
				return false;
			}
			if ($strName != "body")
			{
				if (RegExpMatch($vValue,'/[\x00-\x20\x7f]/'))
				{
					// Cookie strings may contain ordinary spaces, but no control bytes.
					if ($strName != "cookies")
					{
						return false;
					}
					if (RegExpMatch($vValue,'/[\x00-\x1f\x7f]/'))
					{
						return false;
					}
				}
			}
			$arrayOptions[$strName] = $vValue;
		}
		if (FindString($arrayOptions["params"],"#") != -1)
		{
			return false;
		}
		$strFragment = "";
		$nFragment = strpos($strURL,"#");
		if ($nFragment !== false)
		{
			$strFragment = substr($strURL,$nFragment);
			$strURL = substr($strURL,0,$nFragment);
		}
		if ($arrayOptions["params"] != "")
		{
			$strSeparator = "?";
			if (FindString($strURL,"?") != -1)
			{
				$strSeparator = "&";
				if (in_array(substr($strURL,-1),array("?","&"),true))
				{
					$strSeparator = "";
				}
			}
			$strURL .= $strSeparator.$arrayOptions["params"];
		}
		$arrayOptions["url"] = $strURL.$strFragment;
		$arrayHeaders = $arrayOptions["headers"];
		if (is_string($arrayHeaders))
		{
			$arrayHeaders = explode("\n",str_replace("\r\n","\n",$arrayHeaders));
			if (ArrayGetLastValue($arrayHeaders) === "")
			{
				array_pop($arrayHeaders);
			}
			if ($arrayOptions["headers"] == "")
			{
				$arrayHeaders = array();
			}
		}
		if (!is_array($arrayHeaders))
		{
			return false;
		}
		$arrayLines = array();
		foreach ($arrayHeaders as $strName => $strValue)
		{
			if (!is_string($strValue))
			{
				return false;
			}
			if (is_int($strName))
			{
				$nColon = strpos($strValue,":");
				if ($nColon === false)
				{
					return false;
				}
				$strName = substr($strValue,0,$nColon);
				$strValue = ltrim(substr($strValue,$nColon+1)," \t");
			}
			if (!RegExpMatch($strName,"/^[!#$%&'*+.^_`|~0-9A-Za-z-]+$/D"))
			{
				return false;
			}
			if (RegExpMatch($strValue,'/[\x00-\x08\x0a-\x1f\x7f]/'))
			{
				return false;
			}
			$arrayLines[] = $strName.": ".$strValue;
		}
		$arrayOptions["headers"] = $arrayLines;
		return $arrayOptions;
	}

 	function ParseHttpResponse($strResponse)
 	{
 		$arrayResponse = array();
 		// HTTP responses may contain binary bodies; use byte offsets throughout.
 		$nPos = strpos($strResponse,"\r\n\r\n");
 		if ($nPos === false)
 		{
 			$arrayResponse["headers"] = $strResponse;
 			$arrayResponse["content"] = "";
 			$arrayResponse["statuscode"] = "";
		}
		else
		{
 			$arrayResponse["headers"] = substr($strResponse,0,$nPos);
 			$arrayResponse["content"] = substr($strResponse,$nPos+4);
 			$nPosStatusCode = strpos($arrayResponse["headers"]," ");
 			$strStatusCode = substr($arrayResponse["headers"],($nPosStatusCode === false)?0:$nPosStatusCode+1,3);
 			$arrayResponse["statuscode"] = $strStatusCode;
		}
 		return $arrayResponse;
 	}

 	function ParseHttpResponseEx($strResponse)
 	{
 		$arrayResponse = ParseHttpResponse($strResponse);

		// Parse headers (cookies and redirect location)
 		$strHeaders = ArrayGetValue($arrayResponse,"headers");
 		if ($strHeaders != "")
 		{
			$arrayHeaderLines = StringExplode($strHeaders,"\n");
			$arrayCookies = array();
			foreach ($arrayHeaderLines as $strLine) 
			{
				if (FindString($strLine,"Location: ") == 0)
				{ 
					$arrayResponse["redirect-location"] = StringTrim(StringSection($strLine,10));
				}
				else if (FindString($strLine,"Set-Cookie: ") == 0)
				{
					$strCookieLine = StringSection($strLine,12);	
					$arrayCookieAttributes = StringExplode($strCookieLine,";",true);
					$strCookieKeyValue = ArrayGetValue($arrayCookieAttributes,0);
					$arrayKeyValue = StringExplode($strCookieKeyValue,"=",true,2);
					$strCookieName = ArrayGetValue($arrayKeyValue,0);
					$strCookieValue = ArrayGetValue($arrayKeyValue,1);
					if ($strCookieName != "")
					{
						$arrayCookies[$strCookieName] = $strCookieValue;
					}
				}
			}
			$arrayResponse["cookies"]	= $arrayCookies;
 		}


 		$strContent = ArrayGetValue($arrayResponse,"content");
 		if ($strContent != "")
 		{
 			libxml_use_internal_errors(true);
 			
 			$domdoc = new DOMDocument();
			$domdoc->recover = true;
			$domdoc->strictErrorChecking = false;
 			
 			$bResult = $domdoc->loadHtml($strContent);

 			if ($bResult == true)
 			{
				// Links
	 			$arrayLinks = array();
	 			$arrayAElements = $domdoc->getElementsByTagName('a');
				foreach ($arrayAElements as $nodeA)
				{
					$arrayLinks[] = $nodeA->getAttribute( "href" );
				}
				$arrayResponse["links"] = $arrayLinks;

 				// Forms
	 			$arrayForms = array();
	 			$arrayFormElements = $domdoc->getElementsByTagName("form");
				foreach ($arrayFormElements as $nodeForm)
				{
					$arrayForm = array();
					//$arrayForm["html"] = $nodeForm->ownerDocument->saveHTML( $nodeForm );
					$arrayForm["action"] = $nodeForm->getAttribute("action");
					$arrayForm["method"] = $nodeForm->getAttribute("method");
					
					$arrayValues = array();
					
					$arrayElementsInput = $nodeForm->getElementsByTagName("input");
					foreach ($arrayElementsInput as $nodeInput)
					{
						$arrayValues[$nodeInput->getAttribute("name")] = $nodeInput->getAttribute("value");
					}
					$arrayElementsTextArea = $nodeForm->getElementsByTagName("textarea");
					foreach ($arrayElementsTextArea as $nodeTextArea)
					{
						$arrayValues[$nodeTextArea->getAttribute("name")] = $nodeTextArea->nodeValue;
					}
					
					$arrayElementsSelect = $nodeForm->getElementsByTagName("select");
					foreach ($arrayElementsSelect as $nodeSelect)
					{
						$strName = $nodeSelect->getAttribute("name");
						$strValue = "";
						$arrayElementsOption = $nodeForm->getElementsByTagName("option");
						foreach ($arrayElementsOption as $nodeOption)
						{
							if ($nodeOption->getAttribute("selected") == "selected")
							{
								$strValue = $nodeOption->getAttribute("value");
							}
						}
						$arrayValues[$strName] = $strValue;
					}
					
					$arrayForm["values"] = $arrayValues;

					$arrayForms[] = $arrayForm;
				}
				$arrayResponse["forms"] = $arrayForms;
 			}
 			
 			// identify meta tags
 			// Identify forms and create a structured array of their parameters 			// Create a link list
 		}
 		return $arrayResponse;
 	}

 	

	function RedirectAndExit($strURL,$strHeaders = '')
	{
		header('Location: '.$strURL);   
		print(
MakeDocType('html5').
'<html>
	<head>
		'.$strHeaders.'
		<meta http-equiv="refresh" content="0; URL='.$strURL.'"/>
		<title>Redirecting</title>
	</head>
	<body>
		<p>Redirecting to '.HtmlEncode($strURL).'</p>  
	</body>
</html>');
		exit();
	}
