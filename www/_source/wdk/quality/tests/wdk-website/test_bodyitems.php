<?php
	

	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct("Test Body Items");
		}
		
		function OnInit()
		{
			parent::OnInit(); 
			$this->SetResult(true);
			return true;
		}
		
		function OnTest()
		{
			parent::OnTest();

			$strURL = "https://".GetRootURL()."quality/testwebsite/?content=test-bodyitems";
			// JavaScript assets may be inserted after the body items.
			$this->TestCase_CheckURL(
				$strURL, 
				array('<body>
	<div>This is not a body item!</div>
	<div id="a">This is a body item!</div>
	<div id="b">And another body item!</div>'));
		}
		

		
	}
	
	
		


		
