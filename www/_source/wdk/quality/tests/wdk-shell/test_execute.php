<?php

	require_once(GetWDKDir()."wdk_shell.inc");

	class CTest extends CUnitTest
	{
		function __construct()
		{
			parent::__construct("ShellExecute and ProcessExecute parameter and result contracts");
		}

		function OnInit()
		{
			parent::OnInit();
			$this->SetResult(false);
			if (PHP_VERSION_ID < 70400)
			{
				$this->Trace("Process tests require PHP 7.4 or newer.");
				return false;
			}
			if (DIRECTORY_SEPARATOR == '\\')
			{
				$this->Trace("Process tests require POSIX pipes.");
				return false;
			}
			$this->SetResult(true);
			return true;
		}

		function Check($bResult, $strLabel)
		{
			if (!$bResult)
			{
				$this->Trace($strLabel);
				$this->SetResult(false);
			}
		}

		function CheckResult($arrayResult, $strStdout, $strStderr, $nReturn)
		{
			$this->Check(is_array($arrayResult), "Expected a result array.");
			if (!is_array($arrayResult))
			{
				return;
			}
			$this->Check(ArrayGetValue($arrayResult,"stdout") === $strStdout, "Unexpected stdout.");
			$this->Check(ArrayGetValue($arrayResult,"stderr") === $strStderr, "Unexpected stderr.");
			$this->Check(ArrayGetValue($arrayResult,"return") === $nReturn, "Unexpected exit code.");
			$this->Check(ArrayKeyExists($arrayResult,"command"), "Missing command metadata.");
		}

		function OnTest()
		{
			parent::OnTest();
			foreach (array("ShellExecute", "ProcessExecute") as $strFunction)
			{
				$this->Trace($strFunction);
				$reflection = new ReflectionFunction($strFunction);
				$this->Check($reflection->getNumberOfParameters() === 1, "Expected exactly one parameter.");
				$this->Check($strFunction(false) === false, "Invalid input was accepted.");
				$this->Check($strFunction(array()) === false, "Missing command was accepted.");
				$this->Check($strFunction("") === false, "Empty command was accepted.");
				$this->Check($strFunction("bad\0command") === false, "NUL command was accepted.");
				$this->Check(
					$strFunction(array("command" => "/bin/true", "params" => false)) === false,
					"Invalid parameters were accepted.");
				$this->Check(
					$strFunction(array("command" => "/bin/true", "env" => false)) === false,
					"Invalid environment was accepted.");

				$this->CheckResult($strFunction("printf output; printf error >&2; exit 7"), "output", "error", 7);
				$this->CheckResult($strFunction(array("command" => "/bin/true")), "", "", 0);
				$this->CheckResult(
					$strFunction
					(
						array
						(
							"command" => "/bin/cat",
							"stdin" => "stdin including EOF\n"
						)
					),
					"stdin including EOF\n", "", 0
				);
			}

			$this->CheckResult
			(
				ShellExecute
				(
					array
					(
						"command" => "printf",
						"params" => array("'%s'", '"$WDK_EXECUTE_TEST"'),
						"env" => array("WDK_EXECUTE_TEST" => "shell environment")
					)
				),
				"shell environment", "", 0
			);
			$this->CheckResult
			(
				ProcessExecute
				(
					array
					(
						"command" => "/bin/sh",
						"params" => array("-c", 'printf "%s" "$WDK_EXECUTE_TEST"'),
						"env" => array("WDK_EXECUTE_TEST" => "process environment")
					)
				),
				"process environment", "", 0
			);
			$this->Check(
				ProcessExecute(array("command" => "/bin/true", "extrainput" => array(2 => "invalid"))) === false,
				"Output descriptor was accepted as input.");
		}
	}
