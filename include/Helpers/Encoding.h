//------------------------------------------------------------
// Name: Encoding.h
//
// Description: Header for encoding helpers
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_HELPERS_ENCODING_H__
#define __HEXAGON_ORION_HELPERS_ENCODING_H__

#include "Base/Uuid.h"
#include <filesystem>
#include <string>

namespace Hexagon::Orion::Helpers::Encoding
{
	std::string Md5Checksum(const std::filesystem::path &filePath);
}


#endif // __HEXAGON_ORION_HELPERS_ENCODING_H__

