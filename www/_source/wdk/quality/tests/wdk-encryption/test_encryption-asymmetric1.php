<?php
	
	require_once(GetWDKDir()."wdk_unittest_encryption-asymmetric.inc");
		
	class CTest extends CEncryptAsymmetricUnitTest
	{
		function __construct()
		{
			parent::__construct();
		}
		




		function OnTest()
		{
			parent::OnTest();

			$this->SetResult(true);
			
			
			$this->TestCase_EncryptAsymmetric(
				"Dies ist ein Test"); 
			
			$this->TestCase_EncryptAsymmetric(
				"A secret message.\nWith some more lines of text\nHurray\nUmlauts: ���"); 

			$this->TestCase_EncryptAsymmetric(
				u("A secret message.\nWith some more lines of text\nUTF-8\nUmlauts: ���")); 


			$this->TestCase_EncryptAsymmetric(
				"A secret message.\nWith some more lines of text\nHurray\nUmlauts: ���\nWith blanks ");


		}
		
	
		
		
	}
	
	

		
