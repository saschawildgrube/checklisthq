<?php

	require_once(GetWDKDir().'wdk_url.inc');

	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct('URL query with encoded first character');
		}

		function OnTest()
		{
			parent::OnTest();
			$this->SetResult(true);
			$aCases = array
			(
				'https://gateway.saxobank.com/sim/openapi/port/v1/accounts/me?%24top=100&%24skip=0' => true,
				'https://example.com/?%41ccountKey=key%2B%2F%3D' => true,
				'https://example.com/?AccountKey=key%2B%2F%3D' => true,
				'https://example.com/?%GGtop=100' => false,
				'https://example.com/?%2' => false,
				'https://example.com/? top=100' => false
			);
			foreach ($aCases as $strURL => $bExpected)
			{
				if (IsValidURL($strURL) !== $bExpected)
				{
					$this->Trace('Unexpected URL validation: '.$strURL);
					$this->SetResult(false);
				}
			}
		}
	}
