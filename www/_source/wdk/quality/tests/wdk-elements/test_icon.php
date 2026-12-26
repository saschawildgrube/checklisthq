<?php
	

	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct('Test Element Icon');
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

			$strURL = 'https://'.GetRootURL().'quality/testwebsite/?content=test-element-icon';

			$this->TestCase_CheckURL(
				$strURL,
				array('<p><i class="fa fa-link fa-fw" aria-hidden="true"></i></p>',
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
					'<p><i class="far fa-file-pdf fa-fw" aria-hidden="true"></i></p>'));
		}
		

		
	}
	
	
		


		
