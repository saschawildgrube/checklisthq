<?php


	function ShellEscapeArgumentString($strArgument)
	{
		$strResult = "'";
		
		if (!IsStringUTF8($strArgument))
		{
			$strArgument = StringEncodeUTF8($strArgument);
		}
		$nLength = mb_strlen($strArgument);	
		
		echo $nLength."\n";
		
		for ($nIndex = 0; $nIndex < $nLength; $nIndex++)
		{
			$nChar = mb_substr($strArgument,$nIndex,1); //$strArgument[$nIndex];
			if ($nChar == "'")
			{
				$strResult .= "'\\".$nChar."'";
			}
			else
			{
				$strResult .= $nChar;
			}
		}
		$strResult .= "'";
		return $strResult;
		
	}

	// Options: command, params (shell fragments), env and stdin.
	// Returns command/stdout/stderr/return on success, or false on execution failure.
	function ShellExecute($vParamsOrCommand)
	{
		if (is_string($vParamsOrCommand))
		{
			$vParamsOrCommand = array("command" => $vParamsOrCommand);
		}
		if (!is_array($vParamsOrCommand))
		{
			return false;
		}

		$vParamsOrCommand += array
		(
			"command" => "",
			"params" => array(),
			"env" => array(),
			"stdin" => ""
		);
		$strCommand = ArrayGetValue($vParamsOrCommand,"command");
		$arrayParams = ArrayGetValue($vParamsOrCommand,"params");
		$arrayEnv = ArrayGetValue($vParamsOrCommand,"env");
		$strStdin = ArrayGetValue($vParamsOrCommand,"stdin");
		if (!is_string($strCommand))
		{
			return false;
		}

		$arrayResult = array();
		$arrayResult['command'] = NULL;
		$arrayResult['stdout'] = NULL;
		$arrayResult['stderr'] = NULL;
		$arrayResult['return'] = NULL;
	   
		if (!is_array($arrayParams))
		{
			return false;	
		}
		if (!is_string($strStdin))
		{
			$strStdin = '';
		}

		foreach ($arrayParams as $strParam)
		{
			if (!is_string($strParam))
			{
				return false;
			}
			$strCommand .= ' '.$strParam;	
		}
		if (trim($strCommand) == '')
		{
			return false;
		}
		if (strpos($strCommand, "\0") !== false)
		{
			return false;
		}
		
		if (!is_array($arrayEnv))
		{
			return false;	
		}

		$descriptorspec = array
		(
			0 => array('pipe', 'r'),  // stdin is a pipe that the child will read from
			1 => array('pipe', 'w'),  // stdout is a pipe that the child will write to
			2 => array('pipe', 'w')   // stderr is a pipe the the child will write to
		);
		$cwd = NULL;
		$pipes = array();
				
		$arrayResult['command'] = $strCommand;
		
		$ea = new CErrorAmnesty();
		
		$ea->Start();
		$process = proc_open(
			$strCommand,
			$descriptorspec,
			$pipes,
			$cwd,
			$arrayEnv);
		$ea->End();
			
		if (is_resource($process)) 
		{
			if ($strStdin != '')
			{
				fwrite($pipes[0],$strStdin);
				fflush($pipes[0]);	
			}
			fclose($pipes[0]);
			$arrayResult['stdout'] = stream_get_contents($pipes[1]);
			$arrayResult['stderr'] = stream_get_contents($pipes[2]);
			fclose($pipes[1]);
			fclose($pipes[2]); 
			$nReturn = proc_close($process);	
			$arrayResult['return'] = $nReturn;
			return $arrayResult;
		}
		return false;
	}

	function SudoShellExecute(
		$strCommand,
		$arrayParams,
		$arrayEnv,
		$strStdin,
		&$arrayResult)
	{
		if ($strCommand == '')
		{
			return false;	
		}
		if (!is_array($arrayParams))
		{
			return false;	
		}
		$arrayParams = ArrayAppend(
			array(
				'-n',
				$strCommand),
			$arrayParams);
		$strCommand = 'sudo';
		
		$arrayResult = ShellExecute(
			array
			(
				"command" => $strCommand,
				"params" => $arrayParams,
				"env" => $arrayEnv,
				"stdin" => $strStdin
			)
		);
		$bResult = ($arrayResult !== false);
			
		if ($bResult == true)
		{
			$nPosSudoErr = FindString(
				ArrayGetValue($arrayResult,'stderr'),
				'sudo: sorry, a password is required to run sudo');
			if ($nPosSudoErr != -1)	
			{
				return false;	
			}
		}
		return $bResult;
	}
	


	// Options: command (executable), params (literal arguments), env, stdin, extrainput.
	// A string is a shell command line; the options array executes without a shell.
	// POSIX pipes are required for concurrent I/O. Returns the result array or false.
	// Input data and arguments are deliberately omitted from result metadata.
	function ProcessExecute($vParamsOrCommand)
	{
		$bCommandString = is_string($vParamsOrCommand);
		if ($bCommandString)
		{
			$vParamsOrCommand = array("command" => $vParamsOrCommand);
		}
		if (!is_array($vParamsOrCommand))
		{
			return false;
		}

		$vParamsOrCommand += array
		(
			"command" => "",
			"params" => array(),
			"env" => array(),
			"stdin" => "",
			"extrainput" => array()
		);
		$strExecutable = ArrayGetValue($vParamsOrCommand,"command");
		$arrayParams = ArrayGetValue($vParamsOrCommand,"params");
		$arrayEnv = ArrayGetValue($vParamsOrCommand,"env");
		$strStdin = ArrayGetValue($vParamsOrCommand,"stdin");
		$arrayExtraInput = ArrayGetValue($vParamsOrCommand,"extrainput");

		$arrayResult = array
		(
			'command' => NULL,
			'stdout' => '',
			'stderr' => '',
			'return' => NULL
		);
		if (PHP_VERSION_ID < 70400)
		{
			return false;
		}
		if (!function_exists('proc_open'))
		{
			return false;
		}
		if (DIRECTORY_SEPARATOR == '\\')
		{
			return false;
		}
		if (!is_string($strExecutable))
		{
			return false;
		}
		if ($strExecutable == '')
		{
			return false;
		}
		if (strpos($strExecutable, "\0") !== false)
		{
			return false;
		}
		if (!is_array($arrayParams))
		{
			return false;
		}
		if (!is_array($arrayEnv))
		{
			return false;
		}
		if (!is_array($arrayExtraInput))
		{
			return false;
		}
		$arrayCommand = array($strExecutable);
		foreach ($arrayParams as $strParam)
		{
			if (!is_string($strParam))
			{
				return false;
			}
			if (strpos($strParam, "\0") !== false)
			{
				return false;
			}
			$arrayCommand[] = $strParam;
		}
		foreach ($arrayEnv as $strName => $strValue)
		{
			if (!is_string($strName))
			{
				return false;
			}
			if ($strName == '')
			{
				return false;
			}
			if (strpbrk($strName, "=\0") !== false)
			{
				return false;
			}
			if (!is_string($strValue))
			{
				return false;
			}
			if (strpos($strValue, "\0") !== false)
			{
				return false;
			}
		}
		if (!is_string($strStdin))
		{
			$strStdin = '';
		}
		$arrayInput = array(0 => $strStdin);
		$arrayDescriptors = array
		(
			0 => array('pipe', 'r'),
			1 => array('pipe', 'w'),
			2 => array('pipe', 'w')
		);
		foreach ($arrayExtraInput as $nDescriptor => $strInput)
		{
			if (!is_int($nDescriptor))
			{
				return false;
			}
			if ($nDescriptor < 3)
			{
				return false;
			}
			if (!is_string($strInput))
			{
				return false;
			}
			$arrayDescriptors[$nDescriptor] = array('pipe', 'r');
			$arrayInput[$nDescriptor] = $strInput;
		}
		$pipes = array();
		$vCommand = $arrayCommand;
		if ($bCommandString)
		{
			$vCommand = $strExecutable;
		}
		$ea = new CErrorAmnesty();
		$ea->Start();
		$process = proc_open($vCommand, $arrayDescriptors, $pipes, NULL, $arrayEnv);
		$ea->End();
		if (!is_resource($process))
		{
			return false;
		}
		$bSuccess = true;
		$arrayOffsets = array();
		foreach ($pipes as $nDescriptor => $pipe)
		{
			if (!stream_set_blocking($pipe, false))
			{
				$bSuccess = false;
			}
			if (isset($arrayInput[$nDescriptor]))
			{
				$arrayOffsets[$nDescriptor] = 0;
			}
		}
		// Pump all descriptors together to avoid full-pipe deadlocks.
		while ($bSuccess)
		{
			$arrayRead = array();
			$arrayWrite = array();
			foreach ($pipes as $nDescriptor => $pipe)
			{
				if (isset($arrayInput[$nDescriptor]))
				{
					if ($arrayOffsets[$nDescriptor] == strlen($arrayInput[$nDescriptor]))
					{
						fclose($pipe);
						unset($pipes[$nDescriptor]);
					}
					else
					{
						$arrayWrite[$nDescriptor] = $pipe;
					}
				}
				else
				{
					if (feof($pipe))
					{
						fclose($pipe);
						unset($pipes[$nDescriptor]);
					}
					else
					{
						$arrayRead[$nDescriptor] = $pipe;
					}
				}
			}
			if (count($pipes) == 0)
			{
				break;
			}
			$arrayExcept = NULL;
			$ea->Start();
			$nReady = stream_select($arrayRead, $arrayWrite, $arrayExcept, NULL);
			$ea->End();
			if ($nReady === false)
			{
				$bSuccess = false;
				break;
			}
			foreach ($arrayWrite as $nDescriptor => $pipe)
			{
				$ea->Start();
				$nWritten = fwrite($pipe, substr($arrayInput[$nDescriptor], $arrayOffsets[$nDescriptor], 8192));
				$ea->End();
				if ($nWritten === false)
				{
					$bSuccess = false;
					break;
				}
				if ($nWritten === 0)
				{
					$bSuccess = false;
					break;
				}
				$arrayOffsets[$nDescriptor] += $nWritten;
			}
			foreach ($arrayRead as $nDescriptor => $pipe)
			{
				$strChunk = fread($pipe, 8192);
				if ($strChunk === false)
				{
					$bSuccess = false;
					break;
				}
				if ($nDescriptor == 1)
				{
					$arrayResult['stdout'] .= $strChunk;
				}
				else
				{
					$arrayResult['stderr'] .= $strChunk;
				}
			}
		}
		foreach ($pipes as $pipe)
		{
			fclose($pipe);
		}
		if (!$bSuccess)
		{
			proc_terminate($process);
		}
		$arrayResult['return'] = proc_close($process);
		if (!$bSuccess)
		{
			$arrayResult['stdout'] = '';
			$arrayResult['stderr'] = '';
			return false;
		}
		return $arrayResult;
	}
