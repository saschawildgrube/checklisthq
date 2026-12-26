<?php

	class CMyContent extends CContent
	{
		function OnRenderContent(&$arrayItems)
		{
			$icon = new CIconElement($this->GetWebsite(), 'default');
			$arrayItems['ELEMENT_ICONS'] = '<p>'.$icon->RenderIcon('link', '').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('discord', 'brands').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('times', 'solid').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('delete', '').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('image', 'regular').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('image', 'solid').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('star', 'regular').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('github', 'brands').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('twitter', 'brands').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('arrows-alt', 'solid').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('expand-arrows-alt', 'solid').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('arrows-alt', 'fas').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('facebook', 'fab').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('facebook', 'brands').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('calendar', 'regular').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('calendar', 'far').'</p>'."\n";
			$arrayItems['ELEMENT_ICONS'] .= '<p>'.$icon->RenderIcon('file-pdf', 'regular').'</p>'."\n";
		}
	}
	
