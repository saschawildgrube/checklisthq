<?php

	require_once(GetWDKDir()."wdk_http.inc");

	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct("HttpRequest options, compatibility and HTTP responses");
		}

		function CheckValue($strCase,$vActual,$vExpected)
		{
			$this->Trace("Checking: ".$strCase);
			$this->Trace("Expected: ".JsonEncode($vExpected));
			$this->Trace("Actual:   ".JsonEncode($vActual));
			if ($vActual !== $vExpected)
			{
				$this->Trace("FAILED: ".$strCase);
				$this->SetResult(false);
			}
			else
			{
				$this->Trace("PASSED: ".$strCase);
			}
			$this->Trace("");
		}

		function OnTest()
		{
			parent::OnTest();
			$this->SetResult(true);
			$strURL = "https://example.com/";
			$arrayOptions = HttpRequestOptions(array("url" => $strURL));
			$this->CheckValue("TLS default",$arrayOptions["verifytls"],true);
			$this->CheckValue("Timeout default",$arrayOptions["timeout"],60);
			$this->CheckValue("Mode default",$arrayOptions["mode"],"get");
			$arrayInvalid = array
			(
				"Missing URL" => array(),
				"Null URL" => array("url" => null),
				"Array URL" => array("url" => array()),
				"Unsupported URL scheme" => array("url" => "ftp://example.com/"),
				"Malformed URL" => array("url" => "invalid"),
				"Newline in URL" => array("url" => $strURL."\n"),
				"Uppercase option name" => array("URL" => $strURL),
				"Unknown option" => array("url" => $strURL,"unknown" => true),
				"Numeric option key" => array("url" => $strURL,0 => "invalid"),
				"Array method" => array("url" => $strURL,"mode" => array()),
				"Unsupported method" => array("url" => $strURL,"mode" => "delete"),
				"Body with GET" => array("url" => $strURL,"body" => ""),
				"Boolean body" => array("url" => $strURL,"mode" => "post","body" => false),
				"Null parameters" => array("url" => $strURL,"params" => null),
				"Nested parameters" => array("url" => $strURL,"params" => array("x" => array())),
				"Object parameters" => array("url" => $strURL,"params" => new stdClass()),
				"Unencoded query space" => array("url" => $strURL,"params" => "x=hello world"),
				"Query fragment" => array("url" => $strURL,"params" => "x=1#fragment"),
				"Negative timeout" => array("url" => $strURL,"timeout" => -1),
				"String timeout" => array("url" => $strURL,"timeout" => "10"),
				"Fractional timeout" => array("url" => $strURL,"timeout" => 1.5),
				"Boolean timeout" => array("url" => $strURL,"timeout" => false),
				"String TLS verification" => array("url" => $strURL,"verifytls" => "false"),
				"Numeric headersinoutput" => array("url" => $strURL,"headersinoutput" => 1),
				"Numeric cookies" => array("url" => $strURL,"cookies" => 1),
				"Cookie header injection" => array("url" => $strURL,"cookies" => "x=1\r\nInjected: yes"),
				"Numeric headers" => array("url" => $strURL,"headers" => 1),
				"Array header value" => array("url" => $strURL,"headers" => array("X-Test" => array())),
				"Invalid header name" => array("url" => $strURL,"headers" => array("Bad Name" => "x")),
				"Header value injection" => array("url" => $strURL,"headers" => array("X-Test" => "x\r\nInjected: yes")),
				"Header without colon" => array("url" => $strURL,"headers" => "No colon"),
				"Bare carriage return in headers" => array("url" => $strURL,"headers" => "X-Test: a\rInjected: yes")
			);
			foreach ($arrayInvalid as $strCase => $arrayInput)
			{
				$this->CheckValue("Reject invalid options: ".$strCase,HttpRequest($arrayInput),false);
			}
			$this->CheckValue("Invalid scalar",HttpRequest(123),false);
			// call_user_func_array deliberately exercises the deprecated compatibility interface.
			$this->CheckValue("Mixed interfaces",call_user_func_array("HttpRequest",array(array("url" => $strURL),null)),false);
			$arrayOptions = HttpRequestOptions
			(
				array
				(
					"url" => $strURL."?existing=1#section",
					"params" => array("q" => "a b&c"),
					"mode" => "PATCH",
					"body" => array("x" => "a b"),
					"cookies" => array("wdk-http-test" => "a b"),
					"headers" => "X-Test: value\r\nAccept-Encoding: gzip\r\n",
					"timeout" => 0,
					"verifytls" => false
				)
			);
			$this->CheckValue("Query before fragment",ArrayGetValue($arrayOptions,"url"),$strURL."?existing=1&q=a+b%26c#section");
			$this->CheckValue("Form body",ArrayGetValue($arrayOptions,"body"),"x=a+b");
			$this->CheckValue("Cookies",ArrayGetValue($arrayOptions,"cookies"),"wdk-http-test=a+b");
			$this->CheckValue("Method normalization",ArrayGetValue($arrayOptions,"mode"),"patch");
			$this->CheckValue("TLS opt-out",ArrayGetValue($arrayOptions,"verifytls"),false);
			$this->CheckValue("Header lines",ArrayGetValue($arrayOptions,"headers"),array("X-Test: value","Accept-Encoding: gzip"));
			$this->CheckValue("Unlimited timeout",ArrayGetValue($arrayOptions,"timeout"),0);
			$arrayOptions = HttpRequestOptions(array("url" => $strURL,"params" => "q=a%20b&x=1","headers" => array("X-Test: one","X-Test: two")));
			$this->CheckValue("Raw query",ArrayGetValue($arrayOptions,"url"),$strURL."?q=a%20b&x=1");
			$this->CheckValue("Repeated headers",ArrayGetValue($arrayOptions,"headers"),array("X-Test: one","X-Test: two"));

			$strEndpoint = "https://".GetRootURL()."quality/testwebsite/?content=test-httprequest";
			$arrayBase = array("url" => $strEndpoint,"timeout" => 10);
			foreach (array("get","post","patch") as $strMode)
			{
				$arrayRequest = $arrayBase;
				$arrayRequest["mode"] = $strMode;
				$arrayRequest["params"] = array("http-test" => "a b");
				$arrayRequest["cookies"] = array("wdk-http-test" => "cookie-value");
				$arrayRequest["headers"] = array("X-WDK-Test" => "header-value");
				$strBody = "";
				if ($strMode != "get")
				{
					$strBody = "raw-body=1";
					$arrayRequest["body"] = $strBody;
				}
				$arrayResponse = JsonDecode(HttpRequest($arrayRequest));
				$this->CheckValue($strMode." method",ArrayGetValue($arrayResponse,"method"),StringUpperCase($strMode));
				$this->CheckValue($strMode." body",ArrayGetValue($arrayResponse,"body"),$strBody);
				$this->CheckValue($strMode." query",ArrayGetValue($arrayResponse,"query"),"content=test-httprequest&http-test=a+b");
				$this->CheckValue($strMode." header",ArrayGetValue($arrayResponse,"header"),"header-value");
				$this->CheckValue($strMode." cookie",ArrayGetValue($arrayResponse,"cookie"),"cookie-value");
			}
			$arrayRequest = $arrayBase;
			$arrayRequest["mode"] = "post";
			$arrayRequest["body"] = array("x" => "a b");
			$arrayRequest["cookies"] = "wdk-http-test=cookie-value";
			$arrayRequest["headers"] = "X-WDK-Test: header-value";
			$arrayResponse = JsonDecode(HttpRequest($arrayRequest));
			$this->CheckValue("POST form",ArrayGetValue($arrayResponse,"body"),"x=a+b");
			$this->CheckValue("Raw cookie",ArrayGetValue($arrayResponse,"cookie"),"cookie-value");
			$this->CheckValue("Raw header",ArrayGetValue($arrayResponse,"header"),"header-value");
			foreach (array("empty" => "","zero" => "0","400" => "wdk-http-error","404" => "wdk-http-error","500" => "wdk-http-error","redirect" => "wdk-http-redirect") as $strCase => $strExpected)
			{
				$arrayRequest = $arrayBase;
				$arrayRequest["headers"] = array("X-WDK-Test-Response" => (string)$strCase);
				$this->CheckValue("Response ".$strCase,HttpRequest($arrayRequest),$strExpected);
				$arrayRequest["headersinoutput"] = true;
				$arrayResponse = ParseHttpResponse(HttpRequest($arrayRequest));
				$this->CheckValue("Response body with headers ".$strCase,$arrayResponse["content"],$strExpected);
				if (in_array((string)$strCase,array("400","404","500"),true))
				{
					$this->CheckValue("HTTP status ".$strCase,$arrayResponse["statuscode"],(string)$strCase);
				}
			}
			$arrayRequest = $arrayBase;
			$arrayRequest["timeout"] = 1;
			$arrayRequest["headers"] = array("X-WDK-Test-Response" => "timeout");
			$this->CheckValue("Transport timeout",HttpRequest($arrayRequest),false);
			$arrayResponse = JsonDecode(HttpRequest($strEndpoint));
			$this->CheckValue("URL shorthand",ArrayGetValue($arrayResponse,"method"),"GET");
			$arrayLegacy = array($strEndpoint,array("x" => "a b"),"post",10,array("wdk-http-test" => "cookie-value"),array("X-WDK-Test" => "legacy"),false,true);
			$arrayResponse = JsonDecode(call_user_func_array("HttpRequest",$arrayLegacy));
			$this->CheckValue("Legacy POST body",ArrayGetValue($arrayResponse,"body"),"x=a+b");
			$this->CheckValue("Legacy headers",ArrayGetValue($arrayResponse,"header"),"legacy");
			$this->CheckValue("Legacy cookies",ArrayGetValue($arrayResponse,"cookie"),"cookie-value");
			$arrayLegacy[1] = "ignored=1";
			$arrayLegacy[2] = "get";
			$arrayResponse = JsonDecode(call_user_func_array("HttpRequest",$arrayLegacy));
			$this->CheckValue("Legacy GET string ignored",ArrayGetValue($arrayResponse,"query"),"content=test-httprequest");
			$arrayLegacy[1] = array("x" => "a b");
			$arrayResponse = JsonDecode(call_user_func_array("HttpRequest",$arrayLegacy));
			$this->CheckValue("Legacy GET array",ArrayGetValue($arrayResponse,"query"),"content=test-httprequest&x=a+b");
			$arrayLegacy[1] = "raw-body=1";
			$arrayLegacy[2] = "post";
			$arrayResponse = JsonDecode(call_user_func_array("HttpRequest",$arrayLegacy));
			$this->CheckValue("Legacy raw POST",ArrayGetValue($arrayResponse,"body"),"raw-body=1");
			$arrayLegacy[6] = true;
			$arrayResponse = ParseHttpResponse(call_user_func_array("HttpRequest",$arrayLegacy));
			$this->CheckValue("Legacy response headers",$arrayResponse["statuscode"],"200");
			$arrayRequest = $arrayBase;
			$arrayRequest["mode"] = "patch";
			$arrayRequest["body"] = "line1\r\nline2\x00";
			$arrayResponse = JsonDecode(HttpRequest($arrayRequest));
			$this->CheckValue("Binary PATCH body",ArrayGetValue($arrayResponse,"body"),$arrayRequest["body"]);
		}
	}
