<?php

	require_once(GetWDKDir()."wdk_module.inc");
	require_once(GetWDKDir()."wdk_ip.inc");
	require_once(GetWDKDir()."wdk_version.inc");
	
	class CServerManagerModule extends CModule
	{
		
		private $m_arrayErrors;
	
		function __construct(
			CWebSite $website,
			$strInstanceID = "",
			$arrayConfig = array())
		{
			parent::__construct(
				$website,
				"system/servermanager",
				$strInstanceID,
				$arrayConfig);
		}
		
		function OnInit()
		{
			$this->m_arrayErrors = array();
			$this->SetOutputItem("RESULT","");
			
			/*
			$arrayToolbarConfig = array(
				"dashboard" => array("help"),
				"help" => array("dashboard")
				);
			*/
			$arrayToolbarConfig = array(
				"dashboard" => array("refresh","autorefresh")
				);
			
			$this->SetToolbarConfig($arrayToolbarConfig);
			
			return parent::OnInit();
		}
		
		function OnRenderModule($strState)
		{
			$this->Trace("OnRenderModule(\"$strState\")");
			switch ($strState)
			{
				case "resetlogs":
					return $this->StateResetLogs();
				case "help":
					return $this->StateHelp();
				case "":
					$this->SetState("dashboard");
				default:
					return $this->StateDashboard();
			}
		}
		
	
		function RenderToolbar()
		{
			$toolbarDef = new CToolbarDefinition();

			if ($this->IsToolVisible("help"))
			{
				$arrayParams = array();
				$arrayParams[$this->GetModuleVarNameState()] = "help";
				$arrayParams[$this->GetModuleVarName("autorefresh")] = $this->GetModuleVar("autorefresh");
				$strLink = $this->GetWebsite()->MakeURL($arrayParams);
				$toolbarDef->AddTool($strLink, "help", "?TID_SERVERMANAGER_TOOL_HELP?");
			}


			if ($this->IsToolVisible("dashboard"))
			{
				$arrayParams = array();
				$arrayParams[$this->GetModuleVarNameState()] = "dashboard";
				$arrayParams[$this->GetModuleVarName("autorefresh")] = $this->GetModuleVar("autorefresh");
				$strLink = $this->GetWebsite()->MakeURL($arrayParams);
				$toolbarDef->AddTool($strLink, "list", "?TID_SERVERMANAGER_TOOL_DASHBOARD?");
			}

			if ($this->IsToolVisible("refresh"))
			{ 
				$arrayParams = array();
				$arrayParams[$this->GetModuleVarNameState()] = "dashboard";
				$arrayParams[$this->GetModuleVarName("autorefresh")] = $this->GetModuleVar("autorefresh");
				$strLink = $this->GetWebsite()->MakeURL($arrayParams);
				$toolbarDef->AddTool($strLink, "sync", "?TID_SERVERMANAGER_TOOL_REFRESH?");
			}


			if ($this->IsToolVisible("autorefresh"))
			{
				$arrayParams = array();
				$arrayParams[$this->GetModuleVarNameState()] = "dashboard";
				$arrayParams[$this->GetModuleVarName("autorefresh")] = $this->GetModuleVar("autorefresh");
				$arrayParams[$this->GetModuleVarName("server_index")] = "";
				$arrayParams[$this->GetModuleVarName("autorefresh")] = "0";
				$strIcon = "pause";
				$strLabel = "?TID_SERVERMANAGER_TOOL_STOP_AUTOREFRESH?";
				if ($this->GetModuleVar("autorefresh") == "0")
				{
					$arrayParams[$this->GetModuleVarName("autorefresh")] = "1";
					$strIcon = "play";
					$strLabel = "?TID_SERVERMANAGER_TOOL_START_AUTOREFRESH?";
				}
				$strLink = $this->GetWebsite()->MakeURL($arrayParams);
				$toolbarDef->AddTool($strLink, $strIcon, $strLabel);
			}

			$toolbar = new CToolbarElement($this->GetWebsite(),"default");
			$this->SetOutputItem("TOOLBAR",$toolbar->RenderToolbar($toolbarDef)); 
		}		
		
		function StateHelp()
		{
			$this->RenderToolBar();
			return "help";
		}		
		
		function GetServers()
		{
			$arrayServers = $this->GetModuleConfig("servers");
			if (is_array($arrayServers) == false)
			{
				$arrayServers = $this->GetConfig("servers");	
				if (is_array($arrayServers) == false)
				{
					$arrayServers = array();
					$arrayWebservices = GetWebservicesDirectory();
					$arrayServers[]	= array(
						"name" => "This",
						"webservice" => ArrayGetValue($arrayWebservices,"system/server")
						);
				}
			}
			if (!is_array($arrayServers))
			{
				return array();	
			}
			return $arrayServers;
		}

		
		function StateResetLogs()
		{
			$strMessage = "?TID_SERVERMANAGER_RESETLOGS_CONFIGERROR?";
			$strStyle = "error";
			$strServerIndex = $this->GetModuleVar("server_index");
			$arrayServers = $this->GetServers();
			if ($strServerIndex != "")
			{
				if (ArrayKeyExists($arrayServers,$strServerIndex))
				{
					$arrayServer = $arrayServers[$strServerIndex];
					$strURL = ArrayGetValue($arrayServer,"webservice","url");
					if ($strURL != "")
					{
						$strServerName = ArrayGetValue($arrayServer,"name");
						$strAccessCode = $this->GetConfig('server_'.StringLowerCase($strServerName).'_accesscode');
						if ($strAccessCode == '')
						{
							$strAccessCode = $this->GetConfig('server_default_accesscode');
						}
						$arrayParams = array();
						$arrayParams["command"] = "resetlogs";
						if ($strAccessCode != "")
						{
							$arrayParams["accesscode"] = $strAccessCode;
						}
						$consumer = new CWebServiceConsumerWebApplication($this->GetWebsite());
						$consumer->ConsumeWebService($strURL,$arrayParams,120);
						$strError = $consumer->GetError();
						$strMessage = "?TID_SERVERMANAGER_RESETLOGS_FAILED?";
						if ($strError == "")
						{
							if ($consumer->GetResultValue("RESETLOGS_SUCCESS") == "1")
							{
								$strMessage = "?TID_SERVERMANAGER_RESETLOGS_SUCCESS?";
								$strStyle = "info";
							}
						}
						$strMessage = HtmlEncode($strServerName).": ".$strMessage;
						if ($strError != "")
						{
							$strMessage .= " (".HtmlEncode($strError).")";
						}
					}
				}
			}
			$message = new CMessageElement($this->GetWebsite(),$strStyle);
			$this->SetOutputItem("RESULT",$message->RenderMessage($strMessage));
			return $this->StateDashboard();
		}


		function StateDashboard()
		{
			$this->SetState("dashboard");
			$this->RenderToolBar();
			
			$arrayServers = $this->GetServers();
			
			$arrayDashboard = array();			
			$arrayDashboard[] = array(
				"NAME" => "?TID_SERVERMANAGER_LABEL_NAME?",
				"STATUS" => "?TID_SERVERMANAGER_LABEL_STATUS?",
				"IP" => "?TID_SERVERMANAGER_LABEL_IP?",
				"LOAD_AVERAGE_1MINUTE" => "?TID_SERVERMANAGER_LABEL_LOAD_AVERAGE_1MINUTE?",
				"LOAD_AVERAGE_5MINUTES" => "?TID_SERVERMANAGER_LABEL_LOAD_AVERAGE_5MINUTES?",
				"LOAD_AVERAGE_15MINUTES" => "?TID_SERVERMANAGER_LABEL_LOAD_AVERAGE_15MINUTES?",
				"DISK_USED_PERCENT" => "?TID_SERVERMANAGER_LABEL_DISK_USED_PERCENT?",
				"PLESK_STATUS" => "?TID_SERVERMANAGER_LABEL_PLESK?",
				"PLESK_VERSION" => "?TID_SERVERMANAGER_LABEL_PLESK_VERSION?",
				"OS_NAME" => "?TID_SERVERMANAGER_LABEL_OS_NAME?",
				"OS_VERSION" => "?TID_SERVERMANAGER_LABEL_OS_VERSION?",
				"PHP_VERSION" => "?TID_SERVERMANAGER_LABEL_PHP_VERSION?",
				"RESETLOGS" => "");
			
			$this->IncludeElement("format");
			$formatError = new CFormatElement($this->GetWebsite(),"testfailed");
			$formatUp = new CFormatElement($this->GetWebsite(),"testpassed");
			$arrayPleskVersions = array();
			$strHighestPleskVersion = "";
			$arrayPHPVersions = array();
			$strHighestPHPVersion = "";
			
			foreach ($arrayServers as $strServerIndex => $arrayServer)
			{
				$strName = ArrayGetValue($arrayServer,"name");
				$strIP = "";
				$strStatus = "?TID_SERVER_STATUS_CONFIGERROR?";
				$strLoadAvg1 = "";
				$strLoadAvg5 = "";
				$strLoadAvg15 = "";
				$strDiskUsedPct = "";
				$strPleskStatus = "";
				$strPleskVersion = "";
				$strOSName = "";
				$strOSVersion = "";
				$strPHPVersion = "";
				if ($strName != "")
				{
					$arrayWebservice = ArrayGetValue($arrayServer,"webservice");
					$strURL = ArrayGetValue($arrayWebservice,"url");
					if ($strURL != "")
					{
						$arrayURL = ParseURL($strURL);
						$strHost = ArrayGetValue($arrayURL,"HOST");
						if ($strHost != "")
						{
							$strIP = GetIPFromHostName($strHost);
							$strServerURL = ArrayGetValue($arrayURL,"PROTOCOL")."://".$strHost;
							$strPort = ArrayGetValue($arrayURL,"PORT");
							if ($strPort != "")
							{
								$strServerURL .= ":".$strPort;
							}
							$link = new CLinkElement($this->GetWebsite(),"default");
							$strName = $link->RenderLink($strServerURL."/",$strName,true);
						}

						$consumer = new CWebServiceConsumerWebApplication($this->GetWebsite());	
						$arrayParams = array();
						$arrayParams["command"] = "status";
						$strServerName = ArrayGetValue($arrayServer,"name");
						$strAccessCode = $this->GetConfig('server_'.StringLowerCase($strServerName).'_accesscode');
						if ($strAccessCode == '')
						{
							$strAccessCode = $this->GetConfig('server_default_accesscode');
						}
						if ($strAccessCode != "")
						{
							$arrayParams["accesscode"] = $strAccessCode;
						}
						$consumer->ConsumeWebService($strURL,$arrayParams,5);
						$strError = $consumer->GetError();
						if ($strError == "ACCESSCODE_REQUIRED" || $strError == "ACCESSCODE_INVALID")
						{
							$strStatus = $formatError->RenderFormat("?TID_SERVER_STATUS_CONFIGERROR?");
						}
						else if ($strError != "")
						{
							$strStatus = $formatError->RenderFormat("?TID_SERVER_STATUS_DOWN?");
						}
						else
						{
							$strStatus = $formatUp->RenderFormat("?TID_SERVER_STATUS_UP?");
							if ($strIP == "")
							{
								$strIP = $consumer->GetResultValue("IP");
							}
							$strLoadAvg1 = $consumer->GetResultValue("LOAD_AVERAGE_1MINUTE");
							if ($strLoadAvg1 > 10)
							{
								$strLoadAvg1 = $formatError->RenderFormat($strLoadAvg1);
							}
							$strLoadAvg5 = $consumer->GetResultValue("LOAD_AVERAGE_5MINUTES");
							if ($strLoadAvg5 > 10)
							{
								$strLoadAvg5 = $formatError->RenderFormat($strLoadAvg5);
							}
							$strLoadAvg15 = $consumer->GetResultValue("LOAD_AVERAGE_15MINUTES");
							if ($strLoadAvg15 > 10)  
							{
								$strLoadAvg15 = $formatError->RenderFormat($strLoadAvg15);
							}
							$strDiskUsedPct = $consumer->GetResultValue("DISK_USED_PERCENT");
							if ($strDiskUsedPct > 90)   
							{
								$strDiskUsedPct = $formatError->RenderFormat($strDiskUsedPct);
							}
							$strPleskVersion = $consumer->GetResultValue("PLESK_VERSION");
							$strOSName = $consumer->GetResultValue("OS_NAME");
							$strOSVersion = $consumer->GetResultValue("OS_VERSION");
							$strPHPVersion = $consumer->GetResultValue("PHP_VERSION");
						}
						$strPleskLinkLabel = "?TID_SERVERMANAGER_LINK_LOGIN?";
						$strPleskURL = "https://".$strHost.":8443/login_up.php";
						$link = new CLinkElement($this->GetWebsite(),"default");							
						$strPleskStatus = $link->RenderLink($strPleskURL,$strPleskLinkLabel,true);						
					} 
				}
				$arrayParams = array();
				$arrayParams[$this->GetModuleVarNameState()] = "resetlogs";
				$arrayParams[$this->GetModuleVarName("autorefresh")] = $this->GetModuleVar("autorefresh");
				$arrayParams[$this->GetModuleVarName("server_index")] = $strServerIndex;
				$strResetLogsURL = $this->GetWebsite()->MakeURL($arrayParams);
				$linkicon = new CLinkIconElement($this->GetWebsite(),"default");
				$strResetLogs = $linkicon->RenderLinkIcon($strResetLogsURL,"broom","?TID_SERVERMANAGER_TOOL_RESETLOGS?");
				$arrayDashboard[] = array(
					"NAME" => $strName,
					"STATUS" => $strStatus,
					"IP" => $strIP,
					"LOAD_AVERAGE_1MINUTE" => $strLoadAvg1,
					"LOAD_AVERAGE_5MINUTES" => $strLoadAvg5,
					"LOAD_AVERAGE_15MINUTES" => $strLoadAvg15,
					"DISK_USED_PERCENT" => $strDiskUsedPct,
					"PLESK_STATUS" => $strPleskStatus,
					"PLESK_VERSION" => $strPleskVersion,
					"OS_NAME" => $strOSName,
					"OS_VERSION" => $strOSVersion,
					"PHP_VERSION" => $strPHPVersion,
					"RESETLOGS" => $strResetLogs);
				$arrayPleskVersions[] = $strPleskVersion;
				if ($strPleskVersion != "" &&
					($strHighestPleskVersion == "" || CompareVersion($strPleskVersion,$strHighestPleskVersion,4) > 0))
				{
					$strHighestPleskVersion = $strPleskVersion;
				}
				$arrayPHPVersions[] = $strPHPVersion;
				if ($strPHPVersion != "" &&
					($strHighestPHPVersion == "" || CompareVersion($strPHPVersion,$strHighestPHPVersion,3) > 0))
				{
					$strHighestPHPVersion = $strPHPVersion;
				}
			}

			if ($strHighestPleskVersion != "")
			{
				foreach ($arrayPleskVersions as $nServerIndex => $strPleskVersion)
				{
					if ($strPleskVersion != "" && CompareVersion($strPleskVersion,$strHighestPleskVersion,4) < 0)
					{
						$arrayDashboard[$nServerIndex+1]["PLESK_VERSION"] = $formatError->RenderFormat($strPleskVersion);
					}
				}
			}

			if ($strHighestPHPVersion != "")
			{
				foreach ($arrayPHPVersions as $nServerIndex => $strPHPVersion)
				{
					if ($strPHPVersion != "" && CompareVersion($strPHPVersion,$strHighestPHPVersion,3) < 0)
					{
						$arrayDashboard[$nServerIndex+1]["PHP_VERSION"] = $formatError->RenderFormat($strPHPVersion);
					}
				}
			}
			
			$table = new CTableElement($this->GetWebsite(),"default");
			$strTable = $table->RenderTable($arrayDashboard,true,false);
			$this->SetOutputItem("TABLE",$strTable);
			$this->SetOutputItem("PAGE_LOADED_DATETIME",$this->GetWebsite()->RenderDateTime(GetTimeNow()));
			

			
			$arrayParams = array();
			$arrayParams[$this->GetModuleVarNameState()] = "dashboard";
			$arrayParams[$this->GetModuleVarName("autorefresh")] = $this->GetModuleVar("autorefresh");
			$arrayParams[$this->GetModuleVarName("server_index")] = "";
			if ($this->GetModuleVar("autorefresh") != "0")
			{
				$this->GetWebsite()->Redirect($this->GetWebsite()->MakeURL($arrayParams),10);
			}
			
			return "dashboard";
		}
		


	}

