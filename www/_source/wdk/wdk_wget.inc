<?php

	require_once("wdk_shell.inc");

	function GetVersionInfoWget()
	{
		$arrayVersion = array();
		$arrayVersion["NAME"] = "wget";
		
		$arrayResult = ShellExecute(
			array
			(
				"command" => "wget",
				"params" => array("-h")
			)
		);
		$bResult = ($arrayResult !== false);

		if ($bResult == true)
		{
			$strStdout = ArrayGetValue($arrayResult,"stdout");
			if ($strStdout != "")
			{
				$arrayResultLines = StringExplode($strStdout,"\n");
				foreach ($arrayResultLines as $strLine)
				{
					$nPos = FindString($strLine,"GNU Wget ");
					if ($nPos != -1)
					{
						$strVersion = StringSection($strLine,9);
						$arrayVersionLine = StringExplode($strVersion,",");
						$strVersion = ArrayGetValue($arrayVersionLine,0);
						$arrayVersion["VERSION"] = $strVersion;
						break;
					}
				}				
			}
		}
		
		

		$arrayResult = ShellExecute(
			array
			(
				"command" => "apt-cache",
				"params" => array("show wget")
			)
		);
		$bResult = ($arrayResult !== false);

		if ($bResult == true)
		{
			$strStdout = ArrayGetValue($arrayResult,"stdout");
			if ($strStdout != "")
			{
				$arrayResultLines = StringExplode($strStdout,"\n");
				foreach ($arrayResultLines as $strLine)
				{
					$nPos = FindString($strLine,"Version: ");
					if ($nPos != -1)
					{
						$strVersion = StringSection($strLine,9);
						$arrayVersion["VERBOSE"] = $strVersion; 
						break;
					}
				}				
			}
		}


		return $arrayVersion;
	}

