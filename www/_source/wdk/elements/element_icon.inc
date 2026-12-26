<?php

	class CIconElement extends CElement
	{
		var $m_arrayAlias;
		function __construct(
			CWebSite $website,
			$strStyleID)
		{
			parent::__construct(
				$website,
				'icon',
				$strStyleID,
				false,
				true);
				
			$this->GetWebsite()->ActivateFontAwesome5();
			
			$this->m_arrayAlias = [];
			$strAliasFile = GetWDKDir()."data/icon-alias-fontawesome.csv";
			if (IsFile($strAliasFile))
			{
				$this->m_arrayAlias = FileReadCSV_RFC4180($strAliasFile);
			}
		}

		function GetIconIdFromAlias($strIconAliasId)
		{
			foreach ($this->m_arrayAlias as $arrayAlias)
			{
				if ($strIconAliasId == ArrayGetValue($arrayAlias,'ALIAS'))
				{
					return ArrayGetValue($arrayAlias,'FONTAWESOME');
				}
			}			
		}
		
		// An explicit variant selects native v5 names where v4 and v5 names overlap.
		function RenderIcon($strIconId, $strVariant = '')
		{
			$strLayoutDef = $this->GetLayoutHTML();
			// Also support existing website layouts copied from the v4 icon templates.
			$strLayoutDef = ReplaceString($strLayoutDef, 'fa fa-{ICONID}', '{VARIANT} fa-{ICONID}');
			
			$arrayItems = array();
			
			$strIconId = StringLowerCase($strIconId);
			$strVariant = StringLowerCase($strVariant);
			$arrayVariants = array('solid' => 'fas', 'regular' => 'far', 'brands' => 'fab',
				'fas' => 'fas', 'far' => 'far', 'fab' => 'fab');
			$strVariant = ArrayGetValue($arrayVariants, $strVariant);
			if ($strVariant == '')
			{
				$strVariant = 'fa';
			}
			$strIconIdFromAlias = $this->GetIconIdFromAlias($strIconId);
			if ($strIconIdFromAlias != '')
			{
				$strIconId = $strIconIdFromAlias;
			}

			$arrayItems['ICONID'] = StringLowerCase($strIconId);
			$arrayItems['VARIANT'] = $strVariant;

			$this->SetOutputItems($arrayItems);
			$strOutput = $this->ReplaceOutputItems($strLayoutDef);
			return $strOutput;			
		}
	}
		
	function GetIconIdByFileCategory($strFileCategory)
	{
		if ($strFileCategory == 'folder')
		{
			return 'folder';
		}
		if ($strFileCategory == 'other')
		{
			return 'file-o';	
		}
		return 'file-'.$strFileCategory.'-o';
	}

