<?php

	function GetRandomInteger($nMax = 0)
	{
		$nRandMax = getrandmax();
		if ($nMax == 0 || $nMax > $nRandMax)
		{
			$nMax = $nRandMax;
		}
		return rand(0,$nMax);	
	}


	function MakeNumericToken($nLength)
	{
		$nLength = min(intval($nLength),40);
		if ($nLength <= 0)
		{
			return "";
		}

		$strToken = "";
		$nDigits = 0;
		while ($nDigits < $nLength)
		{
			$nRemaining = $nLength-$nDigits;
			$strRandom = random_bytes($nRemaining);
			for ($nIndex = 0; $nIndex < $nRemaining; $nIndex++)
			{
				$nByte = ord($strRandom[$nIndex]);
				// Reject values outside a multiple of ten to keep digits uniformly distributed.
				if ($nByte < 250)
				{
					$strToken .= (string)($nByte % 10);
					$nDigits++;
				}
			}
		}

		return $strToken;
	}
	
	function MakeHexToken($nLength)
	{
		if ($nLength <= 0)
		{
			return "";	
		}
		$strToken = sha1(microtime(true).rand());
		$strToken = StringLowerCase($strToken);
		$strToken = StringSection($strToken,0,min(intval($nLength),40));
		return $strToken;
	}	
	
	function MakeUniqueToken($strHaystack, $arrayTokens)
	{
		if (!is_array($arrayTokens))
		{
			$arrayTokens = array();
		}
		do
		{
			$bDone = true;
			$strUniqueToken = MakeNumericToken(10);
			if ($strHaystack != "")
			{
				if (FindString($strHaystack,$strUniqueToken) != -1)
				{
					$bDone = false;
				}
			}
			if ($bDone == true)
			{
				foreach ($arrayTokens as $strToken)
				{
					if ($strToken != "")
					{
						if (FindString($strUniqueToken,$strToken) != -1)
						{
							$bDone = false;
						}
					}
				}
			}
		} while(!$bDone);	
		
		return $strUniqueToken;
	}
	

