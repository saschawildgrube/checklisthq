<?php

	require_once("wdk_json.inc");

	/*
	 * Secure data containers
	 *
	 * UnserializeDecrypt($payload,$password) reads both authenticated envelopes
	 * and Legacy data. SerializeEncrypt($password) always writes an authenticated
	 * envelope, including after a Legacy read. Reads return true/false; writes
	 * return a string/false. Failed reads clear data and header state. Failed
	 * writes preserve the previous header. IsLegacy() identifies a Legacy read
	 * and resets after a successful write or a new read attempt.
	 *
	 * Persistence belongs to the caller. Keyrings upgrade on their next normal
	 * save; read-only operations do not update the database. No migration call,
	 * endpoint or script is required. Never persist false after a failed write;
	 * Passvault checks encryption success before replacing stored payloads.
	 *
	 * Runtime and deployment
	 * Writes and authenticated reads require PHP Sodium with Argon2id and
	 * XChaCha20-Poly1305. CSecureDataContainer::IsSupported() checks support.
	 * Each derivation uses two Argon2id passes and 64 MiB; account for concurrent
	 * requests. Deploy readers and writers together on every node sharing data.
	 * Earlier WDK code cannot read authenticated envelopes; retain normal data
	 * backups and do not roll back only the readers after new writes begin.
	 * Legacy reads do not need Sodium. Missing Sodium never enables Legacy
	 * writes: writes fail, and website login requiring a new payload fails.
	 * SetAlgorithm(), SetHashMethod() and SetInitVector() remain callable for
	 * source compatibility, but writes use the fixed suite and fresh salt/nonce.
	 *
	 * Legacy compatibility
	 * Supported Legacy envelopes use Rijndael-128/192/256 CBC and sha1, bcrypt7
	 * or bcrypt12 derivation. A missing/empty hashmethod means sha1. Shared
	 * Legacy encryption functions are unchanged. Both serialized layers use
	 * this data-only parser, never PHP unserialize(), class loading or callbacks.
	 * Arrays, strings, integers, floats, booleans and null are accepted. Byte
	 * lengths and complete consumption are checked. Objects, custom serialization,
	 * enums, references/cycles, duplicate keys, unknown fields and unsupported
	 * algorithm/hash names are rejected. Object identity and reference aliases
	 * are outside the data schema. Legacy data has no authentication tag; safe
	 * parsing cannot retrospectively authenticate it. Authentication applies
	 * after saving. Failed authenticated reads never fall back to Legacy.
	 *
	 * Parsing limits: 64 levels, 100,000 nodes, 64 MiB encoded envelope, 16 MiB
	 * plaintext. Writes also have a conservative 16 MiB aggregate allocation
	 * budget. Oversized data fails without partial results. Legacy data must
	 * be representable within these limits before it is accepted.
	 *
	 * Envelope
	 * Transport is WDKSDC: followed by Base64 of JsonEncode() output with exactly
	 * these fields: algorithm (xchacha20poly1305), hashmethod
	 * (argon2id13-2-67108864), salt (Base64 of 16 random bytes), initvector
	 * (Base64 of a fresh 24-byte nonce), payload (Base64 ciphertext plus tag).
	 * There is no version field. The 32-byte key comes from sodium_crypto_pwhash
	 * with SODIUM_CRYPTO_PWHASH_ALG_ARGON2ID13, opslimit 2, memlimit 67108864.
	 * Input envelopes cannot choose the derivation cost.
	 * Additional authenticated data is WDKSDC: plus one NUL byte, followed by
	 * algorithm, hashmethod, decoded salt, decoded nonce and context in that
	 * fixed order. Each byte string has a four-byte unsigned big-endian length
	 * prefix. No JSON renderer participates in this authentication encoding.
	 * JSON whitespace, indentation, escaped slashes and member order do not
	 * affect validation. Exactly five distinct string fields are required.
	 * Context is the optional third argument to UnserializeDecrypt() and second
	 * argument to SerializeEncrypt(); it defaults to an empty string. Plaintext
	 * is decoded only after authenticated decryption succeeds.
	 * Earlier authenticated envelopes used compact or four-space/LF JSON header
	 * bytes as AAD. Read-only compatibility reconstructs those two historical
	 * byte layouts explicitly, independently of the current JSON renderer and
	 * the incoming transport formatting. Each requires a valid authentication
	 * tag; failure never bypasses authentication or enables PHP deserialization.
	 * Saving always uses the binary authentication encoding described above.
	 *
	 * Plaintext uses JsonEncode()/JsonDecode() and a typed tree rooted at an array:
	 *   ["a", [[key, value], ...]]: ordered entries, integer/string keys only.
	 *   ["s", "base64"]: binary-safe string, including keys.
	 *   ["i", "decimal"]: integer with exact current-platform representation.
	 *   ["d", "base64"]: eight-byte network-order double, including signed zero,
	 *                     infinity and NaN.
	 *   ["b", true] or ["b", false]: boolean.  ["n"]: null.
	 * Classes and automatic object conversion are never supported. Shared
	 * CDataContainer, ArrayPack() and ArrayUnpack() behavior is unchanged.
	 *
	 * Website sessions
	 * CEncryptionDynamicWebSite retains its two transport slices. A successful
	 * Legacy load prepares replacement slices for the normal session save and
	 * rendered links without forcing sign-out. The password is a random 32-byte
	 * secret encoded as Base64, stored only in the server session as
	 * secretpayload_key. It is captured from the validated session response
	 * before public variables are merged. Request parameters cannot supply or
	 * overwrite this key. Context binds the session owner and session ID using
	 * website-secretpayload: plus NUL and the two length-prefixed byte strings
	 * (four-byte unsigned big-endian lengths). Reads also accept the two earlier
	 * JSON context layouts; normal writes do not depend on JSON formatting.
	 * Clearing the payload clears the key. A failed upgrade leaves Legacy
	 * transport slices intact. New storage requires a server session. Older tabs
	 * may need refreshed links after an upgrade because the server slice changed.
	 *
	 * Verification
	 * Tests include fixtures embedded in the corresponding test, generated from
	 * the unchanged Legacy writer with fixed inputs, never user data. They cover
	 * all nine algorithm/hash combinations, automatic upgrades, binary/scalar
	 * preservation, malformed data, object rejection without callbacks, limits,
	 * wrong passwords, modified envelopes, context binding and session upgrades.
	 */

	define("SECUREDATA_MAX_BYTES",16777216);
	define("SECUREDATA_MAX_DEPTH",64);
	define("SECUREDATA_MAX_NODES",100000);

	function SecureDataDecodeBase64($strValue)
	{
		if (!is_string($strValue))
		{
			return false;
		}
		if (strlen($strValue) > SECUREDATA_MAX_BYTES * 4)
		{
			return false;
		}
		return base64_decode($strValue,true);
	}

	function SecureDataEncode($arrayData)
	{
		$nNodes = 0;
		$nBytes = 0;
		$vNode = null;
		if (!SecureDataEncodeNode($arrayData,$vNode,0,$nNodes,$nBytes))
		{
			return false;
		}
		$strJSON = JsonEncode($vNode);
		if (!is_string($strJSON))
		{
			return false;
		}
		if (strlen($strJSON) > SECUREDATA_MAX_BYTES)
		{
			return false;
		}
		return $strJSON;
	}

	function SecureDataDecode($strJSON)
	{
		if (!is_string($strJSON))
		{
			return false;
		}
		if (strlen($strJSON) > SECUREDATA_MAX_BYTES)
		{
			return false;
		}
		// Valid string values are Base64, so these characters occur only in
		// structure. Bound allocations before JsonDecode builds its tree.
		if (substr_count($strJSON,",") > SECUREDATA_MAX_NODES * 3)
		{
			return false;
		}
		if (substr_count($strJSON,"[") > SECUREDATA_MAX_NODES * 2)
		{
			return false;
		}
		if (strpos($strJSON,"{") !== false)
		{
			return false;
		}
		$vNode = JsonDecode($strJSON);
		if (json_last_error() !== JSON_ERROR_NONE)
		{
			return false;
		}
		$nNodes = 0;
		$arrayData = null;
		if (!SecureDataDecodeNode($vNode,$arrayData,0,$nNodes))
		{
			return false;
		}
		if (!is_array($arrayData))
		{
			return false;
		}
		return $arrayData;
	}

	function SecureDataCheckLimit($nDepth,&$nNodes)
	{
		$nNodes++;
		if ($nNodes > SECUREDATA_MAX_NODES)
		{
			return false;
		}
		return $nDepth <= SECUREDATA_MAX_DEPTH;
	}

	function SecureDataEncodeNode($vValue,&$vNode,$nDepth,&$nNodes,&$nBytes)
	{
		// Bound aggregate allocation before building the JSON tree.
		$nBytes += 32;
		if (is_string($vValue))
		{
			$nBytes += 4 * ceil(strlen($vValue) / 3);
		}
		if ($nBytes > SECUREDATA_MAX_BYTES)
		{
			return false;
		}
		if (!SecureDataCheckLimit($nDepth,$nNodes))
		{
			return false;
		}
		if (is_array($vValue))
		{
			$arrayEntries = array();
			foreach ($vValue as $vKey => $vChild)
			{
				$vKeyNode = null;
				$vChildNode = null;
				if (!SecureDataEncodeNode($vKey,$vKeyNode,$nDepth+1,$nNodes,$nBytes))
				{
					return false;
				}
				if (!SecureDataEncodeNode($vChild,$vChildNode,$nDepth+1,$nNodes,$nBytes))
				{
					return false;
				}
				$arrayEntries[] = array($vKeyNode,$vChildNode);
			}
			$vNode = array("a",$arrayEntries);
		}
		else if (is_string($vValue))
		{
			if (strlen($vValue) > SECUREDATA_MAX_BYTES)
			{
				return false;
			}
			$vNode = array("s",base64_encode($vValue));
		}
		else if (is_int($vValue))
		{
			$vNode = array("i",(string)$vValue);
		}
		else if (is_float($vValue))
		{
			// Network-order doubles preserve negative zero and non-finite values too.
			$vNode = array("d",base64_encode(pack("E",$vValue)));
		}
		else if (is_bool($vValue))
		{
			$vNode = array("b",$vValue);
		}
		else if (is_null($vValue))
		{
			$vNode = array("n");
		}
		else
		{
			return false;
		}
		return true;
	}

	function SecureDataDecodeNode($vNode,&$vValue,$nDepth,&$nNodes)
	{
		if (!SecureDataCheckLimit($nDepth,$nNodes))
		{
			return false;
		}
		if (!is_array($vNode))
		{
			return false;
		}
		if ($vNode === array("n"))
		{
			$vValue = null;
			return true;
		}
		if (count($vNode) !== 2)
		{
			return false;
		}
		if (!is_string($vNode[0]))
		{
			return false;
		}
		switch ($vNode[0])
		{
			case "s":
				$vValue = SecureDataDecodeBase64($vNode[1]);
				return $vValue !== false;
			case "i":
				if (!is_string($vNode[1]))
				{
					return false;
				}
				$vValue = (int)$vNode[1];
				return (string)$vValue === $vNode[1];
			case "d":
				$strBytes = SecureDataDecodeBase64($vNode[1]);
				if ($strBytes === false)
				{
					return false;
				}
				if (strlen($strBytes) !== 8)
				{
					return false;
				}
				$arrayDouble = unpack("Evalue",$strBytes);
				$vValue = $arrayDouble["value"];
				return true;
			case "b":
				$vValue = $vNode[1];
				return is_bool($vValue);
			case "a":
				if (!is_array($vNode[1]))
				{
					return false;
				}
				$vValue = array();
				foreach ($vNode[1] as $arrayEntry)
				{
					if (!is_array($arrayEntry))
					{
						return false;
					}
					if (count($arrayEntry) !== 2)
					{
						return false;
					}
					$vKey = null;
					$vChild = null;
					if (!SecureDataDecodeNode($arrayEntry[0],$vKey,$nDepth+1,$nNodes))
					{
						return false;
					}
					if (!is_int($vKey))
					{
						if (!is_string($vKey))
						{
							return false;
						}
					}
					if (array_key_exists($vKey,$vValue))
					{
						return false;
					}
					if (!SecureDataDecodeNode($arrayEntry[1],$vChild,$nDepth+1,$nNodes))
					{
						return false;
					}
					$vValue[$vKey] = $vChild;
				}
				return true;
		}
		return false;
	}

	function SecureDataDecodeLegacy($strSerialized)
	{
		if (!is_string($strSerialized))
		{
			return false;
		}
		if (strlen($strSerialized) > SECUREDATA_MAX_BYTES * 4)
		{
			return false;
		}
		$nOffset = 0;
		$nNodes = 0;
		$vValue = null;
		if (!SecureDataReadLegacyNode($strSerialized,$nOffset,$vValue,0,$nNodes))
		{
			return false;
		}
		if ($nOffset !== strlen($strSerialized))
		{
			return false;
		}
		if (!is_array($vValue))
		{
			return false;
		}
		return $vValue;
	}

	function SecureDataReadLegacyNode($strData,&$nOffset,&$vValue,$nDepth,&$nNodes)
	{
		if (!SecureDataCheckLimit($nDepth,$nNodes))
		{
			return false;
		}
		if (substr($strData,$nOffset,2) === "N;")
		{
			$nOffset += 2;
			$vValue = null;
			return true;
		}
		// Only scalar and array tokens are accepted; O/C/E/R/r never reach PHP.
		$arrayMatch = array();
		if (preg_match('/\G([bidsa]):([^:;]{1,64})([:;])/',$strData,$arrayMatch,0,$nOffset) !== 1)
		{
			return false;
		}
		$nOffset += strlen($arrayMatch[0]);
		$strType = $arrayMatch[1];
		$strValue = $arrayMatch[2];
		if (in_array($strType,array("b","i","d"),true))
		{
			if ($arrayMatch[3] !== ";")
			{
				return false;
			}
			if ($strType === "b")
			{
				$vValue = $strValue === "1";
				return in_array($strValue,array("0","1"),true);
			}
			if ($strType === "i")
			{
				$vValue = (int)$strValue;
				return (string)$vValue === $strValue;
			}
			if ($strValue === "NAN")
			{
				$vValue = NAN;
				return true;
			}
			if ($strValue === "INF")
			{
				$vValue = INF;
				return true;
			}
			if ($strValue === "-INF")
			{
				$vValue = -INF;
				return true;
			}
			if (preg_match('/\A-?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:[Ee][+-]?[0-9]+)?\z/',$strValue) !== 1)
			{
				return false;
			}
			$vValue = (float)$strValue;
			return is_finite($vValue);
		}
		if ($arrayMatch[3] !== ":")
		{
			return false;
		}
		$nLength = (int)$strValue;
		if ((string)$nLength !== $strValue)
		{
			return false;
		}
		if ($nLength < 0)
		{
			return false;
		}
		if ($strType === "s")
		{
			if ($nLength > strlen($strData) - $nOffset - 3)
			{
				return false;
			}
			if (substr($strData,$nOffset,1) !== '"')
			{
				return false;
			}
			if (substr($strData,$nOffset+1+$nLength,2) !== '";')
			{
				return false;
			}
			$vValue = substr($strData,$nOffset+1,$nLength);
			$nOffset += $nLength+3;
			return true;
		}
		if ($nLength > SECUREDATA_MAX_NODES)
		{
			return false;
		}
		if (substr($strData,$nOffset,1) !== "{")
		{
			return false;
		}
		$nOffset++;
		$vValue = array();
		for ($nIndex = 0; $nIndex < $nLength; $nIndex++)
		{
			$vKey = null;
			$vChild = null;
			if (!SecureDataReadLegacyNode($strData,$nOffset,$vKey,$nDepth+1,$nNodes))
			{
				return false;
			}
			if (!is_int($vKey))
			{
				if (!is_string($vKey))
				{
					return false;
				}
			}
			if (array_key_exists($vKey,$vValue))
			{
				return false;
			}
			if (!SecureDataReadLegacyNode($strData,$nOffset,$vChild,$nDepth+1,$nNodes))
			{
				return false;
			}
			$vValue[$vKey] = $vChild;
		}
		if (substr($strData,$nOffset,1) !== "}")
		{
			return false;
		}
		$nOffset++;
		return true;
	}
