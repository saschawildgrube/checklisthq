<?php
	
	require_once(GetWDKDir().'wdk_unittest.inc');
	
	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct('Test Generic Output Items');
		}
		
		function OnInit()
		{
			parent::OnInit(); 
			return true;
		}
		
		function TestCase_GenericOutputItem($strContent,$arrayExpectedOutput)
		{
			$this->TestCase_CheckURL(
				$strTestWebsiteURL = 'https://'.GetRootURL().'quality/testwebsite/?content='.$strContent,
				$arrayExpectedOutput);
			
			$this->Trace('');	
			$this->Trace('');	
			
		}
		
		function OnTest()
		{
			parent::OnTest();
			
			$this->SetResult(true);
			
			$this->TestCase_GenericOutputItem(
				'test-genericoutputitem',
				array(
					HtmlEncode('https://'.GetRootURL().'quality/testwebsite/en'),
					HtmlEncode('https://'.GetRootURL().'quality/testwebsite/en/'),
					HtmlEncode('https://'.GetRootURL().'quality/testwebsite/?layout=default&command=image&id=test'),
					'<p><i class="fa fa-link fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="fab fa-discord fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="fas fa-times fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="fa fa-times fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="far fa-image fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="fas fa-image fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="far fa-star fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="fab fa-github fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="fab fa-twitter fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="fas fa-arrows-alt fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="fas fa-expand-arrows-alt fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="fas fa-arrows-alt fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="fab fa-facebook fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="fab fa-facebook fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="far fa-calendar fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="far fa-calendar fa-fw" aria-hidden="true"></i></p>',
					'<p><i class="far fa-file-pdf fa-fw" aria-hidden="true"></i></p>'
				)
				);

				
				
		}
		
		function OnCleanup()
		{
			parent::OnCleanup();
			return true;
		}
		
		
	}
	
	
		


		
