<?php

	require_once(GetWDKDir().'wdk_json.inc');

	function ActivateMermaid(CWebsite $website)
	{
		$strVersion = '12.3.0';
		$strScriptID = 'mermaid-'.$strVersion.'.min';
		$strFileName = $strScriptID.'.js';
		if (IsFile($website->GetJavaScriptsDir().$strFileName))
		{
			$strConfig = JsonEncode(array('url' => $website->GetRootURL().'js/'.$strFileName));
			$website->AddJavaScriptSourceCode('mermaid-sdk', '
window.MermaidDistributionReady = new Promise((resolve, reject) =>
{
	const config = '.$strConfig.';
	const script = document.createElement("script");
	script.async = true;
	script.onload = resolve;
	script.onerror = () => reject(new Error("Unable to download the Mermaid distribution."));
	script.src = config.url;
	document.head.appendChild(script);
});');
		}
		else
		{
			$website->AddJavaScript('mermaid-sdk', $strScriptID, false);
		}
		$website->AddJavaScript('mermaid');
		$website->AddStyleSheet('mermaid');

		return true;
	}
