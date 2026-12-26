<?php
	
	require_once(GetWDKDir().'wdk_unittest_recursivefilecheck.inc');
	
	class CTest extends CUnitTestRecursiveFileCheck
	{
		function __construct()
		{
			parent::__construct('Check for deprecated functions and classes in php source code');
		}
		 
		
		
		// Return source lines containing direct global HttpRequest calls with >1 argument.
		function FindDeprecatedHttpRequestCalls($strSource)
		{
			$arrayTokens = array();
			foreach (token_get_all($strSource) as $vToken)
			{
				if (is_array($vToken))
				{
					if (in_array($vToken[0],array(T_WHITESPACE,T_COMMENT,T_DOC_COMMENT),true))
					{
						continue;
					}
				}
				$arrayTokens[] = $vToken;
			}
			$arrayLines = array();
			$nCount = ArrayCount($arrayTokens);
			for ($nIndex = 0; $nIndex < $nCount; $nIndex++)
			{
				$vToken = $arrayTokens[$nIndex];
				if (!is_array($vToken))
				{
					continue;
				}
				if (StringLowerCase(ltrim($vToken[1],"\\")) != "httprequest")
				{
					continue;
				}
				if ($nIndex > 0)
				{
					$vPrevious = $arrayTokens[$nIndex-1];
					if (is_array($vPrevious))
					{
						if (in_array($vPrevious[0],array(T_FUNCTION,T_OBJECT_OPERATOR,T_DOUBLE_COLON,T_NEW),true))
						{
							continue;
						}
						if (in_array($vPrevious[1],array("?->","&"),true))
						{
							continue;
						}
					}
					if ($vPrevious == "&")
					{
						continue;
					}
				}
				if (ArrayGetValue($arrayTokens,$nIndex+1) !== "(")
				{
					continue;
				}
				$nDepth = 1;
				for ($nArgument = $nIndex+2; $nArgument < $nCount; $nArgument++)
				{
					$vPart = $arrayTokens[$nArgument];
					if (is_array($vPart))
					{
						if (in_array($vPart[0],array(T_CURLY_OPEN,T_DOLLAR_OPEN_CURLY_BRACES),true))
						{
							$nDepth++;
						}
						continue;
					}
					if (in_array($vPart,array("(","[","{"),true))
					{
						$nDepth++;
					}
					else if (in_array($vPart,array(")","]","}"),true))
					{
						$nDepth--;
						if ($nDepth == 0)
						{
							break;
						}
					}
					else if ($vPart == ",")
					{
						if ($nDepth == 1)
						{
							if (ArrayGetValue($arrayTokens,$nArgument+1) !== ")")
							{
								$arrayLines[] = $vToken[2];
								break;
							}
						}
					}
				}
			}
			return $arrayLines;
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
				if ($strFileName == 'test_deprecated.php')
				{
					return;	
				}


				foreach ($this->FindDeprecatedHttpRequestCalls(FileRead($strFilePath)) as $nLine)
				{
					$this->Trace($strFilePath.":".$nLine.": HttpRequest positional arguments are deprecated; use one options array.");
					$this->SetResult(false);
				}
				$arrayRegExp = array
					(
						'/[^gy]CheckCharSet\(/',
						'/CContentDefault/',
						'/CUsersWebsite/',
						'/RenderFormGeneric/',
						'/->Log\(/',
						'/->Event\(/',
						'/(=\s*|\.\s*|return\s+|=>\s*|\(\s*)GetWebserviceURL\s*\(/',
						'/"databasesupport"/',
						'/"maxcontentsize"/',
						"/\"nolog\"/",
						"/\"noevents\"/",
						"/\"maxtimeout\"/",
						"/\[\"statushistory\"\]/",
						"/\"remotesites\"/",
						"/\"requesttimeout\"/",
						"/\"maxattempts\"/",
						"/\"maxseconds\"/",
						"/\"maxtests\"/",
						"/\"retryonrequesterror\"/",
						'/\["media"\]/',
						"/\[\"doctype\"\]/",
						"/MakeLink\(/",
						"/ReadFile"."CSV/",
						"/GetDataArrayFromCSV\(/",
						"/\"session_support\"/",
						"/MakeSQL_PrefixTableNamesInQuery(/",
						"/\tTestURL\(/",
						"/\tMonitorURL\(/",
						"/TestServer\(/",
						"/TestDomain\(/",
						"/CUnitTestURL/",
						"/CUnitTestDomain/",
						"/CUnitTestServer/",
						"/wdk_unittest_url.inc/",
						"/wdk_unittest_domain.inc/",
						"/wdk_unittest_server.inc/",
						'/ xmlns="http://www.w3.org/1999/xhtml"/',
						"/GetBoolString/",
						'"assembly_blacklist"/',
						'/VerifyTextID/',
						'/GetInvalidTextIDs/',
						'/wdk_dns.inc/',
						'/mysql_/',
						'/MakeSQL_Assignment\(/',
						"/MakeSQL_Value\(/",
						"/MakeSQL_Field\(/",
						"/MakeSQL_Fields\(/",
						"/MakeSQL_Table\(/",
						"/MakeSQL_EscapeString\(/",
						"/MakeSQL_ConditionalExpression\(/",
						"/CallbackCheckParam\(/",
						'/"phpwarning"/',
						'/CallbackRenderImage\(/',
						'/function CallbackCheckInputValues\(\$strEntity,\$bAdd,\&\$arrayItem,\&\$arrayErrors\)/',
						'/function CallbackPrepareItemDataExport\(\$strEntity,\$strItemIndex,\&\$arrayItem\)/',
						'/function CallbackPrepareItemDataImport\(\$strEntity,\$bAdd,\&\$arrayItem\)/',
						'/"tidwarning"/',
						'/unintendedoutputcheck_defuse/',
						'/"maxcontentsize"/',
						'/\-\>IncludeElement\((\"|\')link(\"|\')\)/',
						'/\-\>IncludeElement\((\"|\')linkicon(\"|\')\)/',
						'/\-\>IncludeElement\((\"|\')list(\"|\')\)/',
						'/\-\>IncludeElement\((\"|\')navigation(\"|\')\)/',
						'/\-\>IncludeElement\((\"|\')message(\"|\')\)/',
						'/\-\>IncludeElement\((\"|\')messagestack(\"|\')\)/',
						'/\-\>IncludeElement\((\"|\')form(\"|\')\)/',
						'/\-\>IncludeElement\((\"|\')toolbar(\"|\')\)/',
						'/\-\>IncludeElement\((\"|\')table(\"|\')\)/',
						'/IsFeatureDisabled\(/',
						'/CHARSET_ALPHALOWERCASE/',
						'/CHARSET_ALPHAUPPERCASE/',
						'/CHARSET_ALPHANUMERICUPPERCASE/',
						'/CHARSET_ALPHANUMERICLOWERCASE/',
						'/\<script language=\"PHP\"\>/',
						'/language="javascript"/', // https://support.google.com/adwords/answer/1722021?hl=de
						'/check_unintendedoutput_defuse/',
						'/E_STRICT/',
						'/TraceArray/',
						'/jsonpretty/',
						'/wdk-progressindicator(\"|\')/',
						'/wdk-progressindicator-download(\"|\')/',
						'/RedirectAtOnce/',
						'/MakeProtocolLink/',
						'/ _construct()/',
						'/linkexternal/',
						'/listdetails/',
						'/filecategory-archive/',
						'/filecategory-folder/',
						'/filecategory-image/',
						'/filecategory-other/',
						'/filecategory-pdf/',
						'/filecategory-text/',
						'/filecategory-web/',
						'/linkstrong/',
						'/notok/',
						'/\-\>IncludeElement\((\"|\')carousel(\"|\')\)/',
						'/\-\>IncludeModule\((\"|\')security\/ssl(\"|\')\);/',
						'/CCountdownElement/',
						'/RenderCountdown/(/',
						'/IsDevice/',
						'/GetDatabaseConfigID/(/',
						'/GetStage\(/',
						'/CBootstrapLayout/',
						'/CBootstrapThemeLayout/',
						'/IncludeAssembly\(/',  
						'/RegisterAssembly\(/',
						'/On_TestCase_CheckFile\(/',
						'/On_TestCase_CheckFolder\(/',
						'/::Callback/',
						'/m_bCallback/',
						'/GetIconIDByFileCategory/',
						'/CDisclaimerModule/',
						'/disclaimerconfirmed/',
						'/strftime/',
						'/strptime/',
						'/\%Y/',
						'/\%H/',
						'/\%h/',						
						'/\%M/',
						'/\%A/',
						'/\%B/',
						'/\%S/',
						'/\%I/',
						'/\%P/',		
						'/\%e/',
						'/\%m/',
						'/\%d/',	
						'/utf8_encode\(/',
						'/utf8_decode\(/',
					);
				
				if ($strFileName != 'wdk_filesys.inc')
				{
					$arrayRegExp[] = '/unlink\(/';
				}					

				if ($strFileName != 'wdk_url.inc')
				{
					$arrayRegExp[] = '/urlencode\(/';
				}

				if ($strFileName != 'wdk_element.inc')
				{
					$arrayRegExp[] = '/$this->m_strLayoutHTML;/';  
				}

				/*
				if ($strFileName != 'wdk_json.inc')
				{
					$arrayRegExp[] = '/json_encode\(/';
					$arrayRegExp[] = '/json_decode\(/';
				}
					*/
			}
			else if (	$strExtention == 'htm'
						||  $strExtention == 'cfg')
			{
				$arrayRegExp = array
					(
						' xmlns=\"http://www.w3.org/1999/xhtml\"',
						'/{MODULE_SSL_ICON}/'		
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
