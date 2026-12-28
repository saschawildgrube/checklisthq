<?php
	
	require_once(GetWDKDir()."wdk_unittest.inc");
	require_once(GetWDKDir()."wdk_php.inc");
	require_once(GetWDKDir()."wdk_version.inc");
		
	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct("php vulnerabilities");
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
		
		
			$arrayVersion = GetVersionInfoPHP();
			$strVersion = ArrayGetValue($arrayVersion,"VERSION");
			$this->Trace("PHP version: ".$strVersion);
			$this->Trace("");

			$this->SetResult(false);


			$this->Trace("Check against php version which are immune against CVE-2014-3668, CVE-2014-3669 and CVE-2014-3670.");
			$this->Trace("Refer to http://php.net/archive/2014.php#id2014-10-16-2");

			if (CompareVersion("5.4.33",$strVersion) == -1)
			{
				$this->Trace("OK: PHP version is 5.4.34 or higher");
				$this->SetResult(true);															
			}

			$this->Trace("");


			$this->Trace("Check PHP2Shell: CVE-2026-109618 and CVE-2026-109619.");
			$this->Trace("Refer to https://www.php.net/archive/2026.php#2026-10-21-5");
			$this->Trace("Version-based check only; vendor backports cannot be detected.");
			
			$arrayFixedVersions = array
			(
				"8.2.35",
				"8.3.36",
				"8.4.27",
				"8.5.12"
			);
			$bPHP2ShellFixed = false;
			foreach ($arrayFixedVersions as $strFixedVersion)
			{
				if (CompareVersion($strVersion,$strFixedVersion,2) == 0)
				{
					// CompareVersion discards prerelease suffixes such as RC1.
					if (version_compare($strVersion,$strFixedVersion,">="))
					{
						$bPHP2ShellFixed = true;
					}
				}
			}
			
			// Later stable branches inherit the fixes; reject earlier 8.6 previews.
			if (version_compare($strVersion,"8.6.0",">="))
			{
				$bPHP2ShellFixed = true;
			}
						
			if ($bPHP2ShellFixed)
			{
				$this->Trace("OK: PHP version meets the PHP2Shell fixed-version requirement.");
			}
			else
			{
				$this->Trace("FAILED: PHP2Shell fixes could not be confirmed. Requires PHP 8.2.35, 8.3.36, 8.4.27, 8.5.12 or a later stable branch.");
				$this->Trace("Update PHP and restart all PHP workers. For vendor backports, verify the installed package with your vendor.");
				$this->SetResult(false);
			}

			$this->Trace("");
			
			if ($this->GetResult() == false)
			{
				$this->Trace("FAILED: PHP version does not meet the checked security requirements!");	
			}
			

		}
	}
		
