//------------------------------------------------------------
// Name: String.h
//
// Description: header for String class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_HELPERS_STRING_H__
#define __HEXAGON_ORION_HELPERS_STRING_H__

#include <boost/uuid/uuid.hpp>
#include <string>

namespace Hexagon::Orion::Helpers
{
	class String
	{
	public:
		static const std::string &Empty();
	};
}


#endif //__HEXAGON_ORION_HELPERS_STRING_H__
