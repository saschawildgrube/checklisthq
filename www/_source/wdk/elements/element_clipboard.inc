<?php

	class CClipboardElement extends CElement
	{
		function __construct(
			CWebSite $website,
			$strStyleID = 'default')
		{
			parent::__construct($website,'clipboard',$strStyleID,false,true);
			$this->AddJavaScript('wdk-element-clipboard','wdk-element-clipboard',false);
			$this->AddStyleSheet('wdk-element-clipboard');
		}

		function RenderClipboardElementId($strLabel,$strTargetID)
		{
			$strSource = ' data-clipboard-target="'.HtmlEncode($strTargetID).'"';
			return $this->RenderClipboardLink($strLabel,$strSource);
		}

		function RenderClipboardText($strLabel,$strValue)
		{
			// Protect displayed text from subsequent template and resource expansion.
			$strOutput = HtmlEncode($strValue);
			$strOutput = ReplaceString($strOutput,'{','&#123;');
			$strOutput = ReplaceString($strOutput,'}','&#125;');
			$strOutput = ReplaceString($strOutput,'?','&#63;');
			if ($strValue != '')
			{
				// Preserve the original value, including whitespace, for copying.
				$strValue = StringEncodeUTF8($strValue);
				$strValue = base64_encode($strValue);
				$strSource = ' data-clipboard-value="'.$strValue.'"';
				$strOutput .= ' '.$this->RenderClipboardLink($strLabel,$strSource);
			}
			return $strOutput;
		}

		protected
		function RenderClipboardLink($strLabel,$strSource)
		{
			$linkicon = new CLinkIconElement($this->GetWebsite(),'default');
			$arrayItems = array();
			$arrayItems['CLIPBOARD_SOURCE'] = $strSource;
			$strToolTip = '?TID_CLIPBOARD_COPY? '.$strLabel;
			$arrayItems['CLIPBOARD_LINK'] = $linkicon->RenderLinkIcon('#','copy',$strToolTip);
			$this->SetOutputItems($arrayItems);
			return $this->ReplaceOutputItems($this->GetLayoutHTML());
		}
	}