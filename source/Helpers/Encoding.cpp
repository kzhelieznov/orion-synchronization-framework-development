//------------------------------------------------------------
// Name: Encoding.h
//
// Description: Encoding helpers implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#define CRYPTOPP_ENABLE_NAMESPACE_WEAK 1

#include "Helpers/Encoding.h"

#include <cryptopp/filters.h>
#include <cryptopp/hex.h>
#include <cryptopp/md5.h>
#include <fstream>

namespace Hexagon::Orion::Helpers::Encoding
{
	namespace
	{
		constexpr auto bufferSize = 65536;
	}

	std::string Md5Checksum(const std::filesystem::path &filePath)
	{
		CryptoPP::Weak::MD5 hash;
		std::string result;
		std::ifstream file(filePath, std::ios::binary);
		if (!file)
		{
			return result;
		}

		std::vector<char> buffer(bufferSize);

		while (file)
		{
			file.read(buffer.data(), buffer.size());
			std::streamsize bytesRead = file.gcount();
			if (bytesRead > 0)
			{
				hash.Update(reinterpret_cast<const CryptoPP::byte*>(buffer.data()), static_cast<size_t>(bytesRead));
			}
		}

		CryptoPP::byte digest[CryptoPP::Weak::MD5::DIGESTSIZE];
		hash.Final(digest);

		CryptoPP::HexEncoder encoder(new CryptoPP::StringSink(result), false);
		encoder.Put(digest, sizeof(digest));
		encoder.MessageEnd();

		return result;
	}
}

