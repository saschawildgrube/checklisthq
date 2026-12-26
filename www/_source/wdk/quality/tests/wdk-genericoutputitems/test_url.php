<?php
	
	require_once(GetWDKDir()."wdk_unittest.inc");
	
	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct("Test generic output item URL");
		}
		
		function OnInit()
		{
			parent::OnInit(); 
			return true;
		}
		
		function TestCase_GenericOutputItems($strContent,$arrayExpectedOutput)
		{
			$this->TestCase_CheckURL(
				$strTestWebsiteURL = "https://".GetRootURL()."quality/testwebsite/?content=test-genericoutputitem-".$strContent,
				$arrayExpectedOutput);
		}
		
		function OnTest()
		{
			parent::OnTest();
			$this->SetResult(true);
			
			$arrayExpectedOutput[] = "1:https://".GetRootURL()."quality/testwebsite/en/test-genericoutputitem-url/";
			$arrayExpectedOutput[] = "2:https://".GetRootURL()."quality/testwebsite/en/";
			$arrayExpectedOutput[] = "3:https://".GetRootURL()."quality/testwebsite/en/";
			$arrayExpectedOutput[] = "4:https://".GetRootURL()."quality/testwebsite/de/";

			$arrayExpectedOutput[] = "5:https://".GetRootURL()."quality/testwebsite/en/only-en/";
			$arrayExpectedOutput[] = "6:https://".GetRootURL()."quality/testwebsite/de/only-en/";
			$arrayExpectedOutput[] = "7:https://".GetRootURL()."quality/testwebsite/en/only-de/";
			$arrayExpectedOutput[] = "8:https://".GetRootURL()."quality/testwebsite/de/only-de/";

			$arrayExpectedOutput[] = "9:https://".GetRootURL()."quality/testwebsite/en/test-routing1/";
			$arrayExpectedOutput[] = "10:https://".GetRootURL()."quality/testwebsite/de/test-routing1/";
			$arrayExpectedOutput[] = "11:https://".GetRootURL()."quality/testwebsite/en/Routing-with-Alias/";
			$arrayExpectedOutput[] = "12:https://".GetRootURL()."quality/testwebsite/de/Routing-mit-Alias/";

			$this->TestCase_GenericOutputItems(
				"url",
				$arrayExpectedOutput);
			
		}
		

		 
		
	} 
	
	
		


		
