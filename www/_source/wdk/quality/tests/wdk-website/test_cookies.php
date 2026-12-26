<?php
	
	require_once(GetWDKDir()."wdk_unittest.inc");
	
	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct("Test Cookie functions");
		}
		
		
		function OnTest()
		{
			parent::OnTest();
			
			$this->SetResult(true);


			$this->TestCase_CheckURL(
				"https://".GetRootURL()."quality/testwebsite/?content=test-cookies",
				array("testcookiepayload"), 
				array(),
				array(),
				array(),
				array("test" => "testcookiepayload"));

		}
		

		
		
	}
	
	
		


		
