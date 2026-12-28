<?php
	
	require_once(GetWDKDir().'wdk_unittest_recursivefilecheck.inc');
	
	class CTest extends CUnitTestRecursiveFileCheck
	{
		function __construct()
		{
			parent::__construct('Check for low level functions and classes where WDK wrappers exist and should be used');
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
				if ($strFileName == 'test_usewdk.php')
				{
					return;	
				}


				$arrayRegExp = array
					(
						'/mysql_/'
					);
				
				if ($strFileName != 'wdk_filesys.inc')
				{
					$arrayRegExp[] = '/unlink\(/';
				}					

				if ($strFileName != 'wdk_url.inc')
				{
					$arrayRegExp[] = '/urlencode\(/';
				}

				/*
				if ($strFileName != 'wdk_json.inc')
				{
					$arrayRegExp[] = '/json_encode\(/';
					$arrayRegExp[] = '/json_decode\(/';
				}
					*/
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
