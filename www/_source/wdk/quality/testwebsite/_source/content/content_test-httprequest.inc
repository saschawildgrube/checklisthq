<?php

	class CMyContent extends CContent
	{
		function OnRenderSpecialContent()
		{
			// Fixed responses for HttpRequest regression tests; echo only selected test fields.
			$strCase = ArrayGetValue($_SERVER,"HTTP_X_WDK_TEST_RESPONSE");
			header("Content-Type: application/json");
			header("Cache-Control: no-store");
			if ($strCase == "empty")
			{
				http_response_code(204);
				exit;
			}
			if ($strCase == "zero")
			{
				print("0");
				exit;
			}
			if ($strCase == "timeout")
			{
				usleep(1500000);
			}
			if (in_array($strCase,array("400","404","500"),true))
			{
				http_response_code((int)$strCase);
				print("wdk-http-error");
				exit;
			}
			if ($strCase == "redirect")
			{
				header("Location: ?content=test-httprequest",true,302);
				print("wdk-http-redirect");
				exit;
			}
			$arrayResponse = array
			(
				"method" => ArrayGetValue($_SERVER,"REQUEST_METHOD"),
				"query" => ArrayGetValue($_SERVER,"QUERY_STRING"),
				"body" => FileReadBinary("php://input"),
				"header" => ArrayGetValue($_SERVER,"HTTP_X_WDK_TEST"),
				"cookie" => $this->GetWebsite()->GetCookie("wdk-http-test")
			);
			print(JsonEncode($arrayResponse));
			exit;
		}
	}
