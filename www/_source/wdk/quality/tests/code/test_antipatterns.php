<?php
	
	require_once(GetWDKDir().'wdk_unittest_recursivefilecheck.inc');
	
	class CTest extends CUnitTestRecursiveFileCheck
	{
		function __construct()
		{
			parent::__construct('Check anti-patterns in php source code');
		}

		function OnInit()
		{
			parent::OnInit();
			$this->SetActive(false);
		}
		 
		
		function OnTestCaseCheckFile($strFilePath)
		{ 
			$arrayRegExp = array();
			$strExtention = GetExtentionFromPath($strFilePath);
			if (	$strExtention == 'inc'
				||  $strExtention == 'php')
			{
				$strFileName = GetFilenameFromPath($strFilePath);
				// we don't want to fail the test because of THIS file!
				if ($strFileName == 'test_antipatterns.php')
				{
					return;	
				}


				$arrayRegExp = array
					(
						// Inline array definitions
						'/foreach\\s*\\(\\s*array\\s*\\(/',

						// Bracket-dot / Method Chaining
						'/\)\s*\.\s*[A-Za-z_]/',

						// Bracket-dot / Array element access
						'/\]\s*\.\s*[A-Za-z_]/'   
					);
			
			}
			$this->CheckFileAgainstRegExp($strFilePath,$arrayRegExp);
		}

		function OnTest()
		{
			parent::OnTest();
			$this->SetResult(true);
			$this->CheckSourceDirectories();
		}
	}
