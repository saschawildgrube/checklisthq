<?php

	require_once(GetWDKDir().'wdk_unittest_recursivefilecheck.inc');

	class CTest extends CUnitTestRecursiveFileCheck
	{
		function __construct()
		{
			parent::__construct('Check that webservice access codes are configured through env.cfg');
		}

		function OnTestCaseCheckFile($strFilePath)
		{
			$strExtention = GetExtentionFromPath($strFilePath);
			if ($strExtention == 'inc' || $strExtention == 'php')
			{
				// Only these WDK files may handle access-code keys directly.
				// Use full paths so application files with the same name are still checked.
				$arrayExceptions = array(
					'wdk_webapplication.inc', // Configuration lookup and trace obfuscation.
					'wdk_webservice.inc', // Request parameters and access-code validation.
					'wdk_webserviceconsumer_webapplication.inc', // Authenticated requests.
					'wdk_unittest_monitoring.inc', // Authenticated monitoring requests.
					'modules/system/testmanager/module_testmanager.inc',
					'modules/system/servermanager/module_servermanager.inc',
					'webservices/system/test/webservice_test.inc',
					'webservices/system/scheduler/webservice_scheduler.inc', // Request handling and log masking.
					'scaffolds/components/entity/scaffold.inc', // Access-code template parameter.
					'quality/tests/webservice-demo-demo/test_basic.php', // Retrieves the configured code.
					'quality/tests/sourcefiles/test_credentialpollution.php'
				);
				foreach ($arrayExceptions as $strException)
				{
					if ($strFilePath == GetWDKDir().$strException)
					{
						return;
					}
				}

				$arrayRegExp = array();
				$arrayRegExp[] = '/"accesscodes?"/';
				$arrayRegExp[] = '/\'accesscodes?\'/';
				$this->CheckFileAgainstRegExp($strFilePath,$arrayRegExp);
			}
		}

		function OnTest()
		{
			parent::OnTest();
			$this->SetResult(true);
			$this->CheckSourceDirectories();
		}
	}
