<?php
	
	require_once(GetWDKDir()."wdk_unittest.inc");
	
	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct("Test Element Portfolio");
		}
		
		function OnInit()
		{
			parent::OnInit(); 
			return true;
		}
		
		function TestCase_PortfolioElement($strContent,$strExpectedOutput)
		{
			$this->TestCase_CheckURL(
				$strTestWebsiteURL = "https://".GetRootURL()."quality/testwebsite/?content=test-element-".$strContent,
				array($strExpectedOutput));			
		}
		
		function OnTest()
		{
			parent::OnTest();
			$this->SetResult(true);

			$strExpected =
'<div>
	<div><div>
		<h2>Title One</h2>
		<img src="https://'.GetRootURL().'quality/testwebsite/images/test.png" alt=""/>
		<p>This is text number one.</p>
		<div><a href="http://www.example.com" target="_blank"><i class="fa fa-external-link fa-fw" aria-hidden="true"></i> Link One</a></div>
	</div></div>
	<div><div>
		<h2>Title Two</h2>
		<img src="https://'.GetRootURL().'quality/testwebsite/images/test.png" alt=""/>
		<p>This is text number two.</p>
		<div><a href="http://www.example.com"><i class="far fa-star fa-fw" aria-hidden="true"></i> Link Two</a></div>
	</div></div>
</div>';

			$this->TestCase_PortfolioElement(
				"portfolio",
				$strExpected);
			

		}
		

		 
		
	} 
	
	
		


		
