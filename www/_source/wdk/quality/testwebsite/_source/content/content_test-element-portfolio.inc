<?php

	class CMyContent extends CContent
	{
		function OnRenderContent(&$arrayItems)
		{
			$this->IncludeElement("portfolio");
			$portfolio = new CPortfolioElement($this->GetWebsite(),"default");
			
			$this->IncludeElement('icon');
			$icon = new CIconElement($this->GetWebsite(), 'default');

			$arrayTeasers = array();
			
			$arrayTeaser["imageurl"] = '{IMAGEURL id="test"}';
			$arrayTeaser["title"] = "Title One";
			$arrayTeaser["text"] = "This is text number one.";
			$arrayTeaser["linktext"] = $icon->RenderIcon('external-link').' Link One';
			$arrayTeaser["linkurl"] = "http://www.example.com";
			$arrayTeaser["external"] = true;
			$arrayTeasers[] = $arrayTeaser;

			$arrayTeaser["imageurl"] = '{IMAGEURL id="test"}';
			$arrayTeaser["title"] = "Title Two";
			$arrayTeaser["text"] = "This is text number two.";
			$arrayTeaser["linktext"] = $icon->RenderIcon('star', 'regular').' Link Two';
			$arrayTeaser["linkurl"] = "http://www.example.com";
			$arrayTeaser["external"] = false;
			$arrayTeasers[] = $arrayTeaser;
			
			$arrayItems["ELEMENT_PORTFOLIO"] = $portfolio->RenderPortfolio($arrayTeasers);
		}
	}
	
