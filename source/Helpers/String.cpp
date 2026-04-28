//------------------------------------------------------------
// Name: String.cpp
//
// Description: implementation for String function
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Helpers/String.h"

#include <string>

namespace Hexagon::Orion::Helpers
{
	const std::string &String::Empty()
	{
		static std::string result;
		return result;
	}


}
