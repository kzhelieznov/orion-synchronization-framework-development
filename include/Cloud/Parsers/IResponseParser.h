//------------------------------------------------------------
// Name: IResponseParser.h
//
// Description: IResponseParser interface
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_RESPONSE_PARSER_INTERFACE_H__
#define __HEXAGON_ORION_CLOUD_PARSER_RESPONSE_PARSER_INTERFACE_H__

#include "Cloud/Model/Node.h"
#include <memory>

namespace Hexagon::Orion::Cloud::Parser
{
	class IResponseParser
	{
	public:
		using Ptr = std::shared_ptr<IResponseParser>;
		virtual ~IResponseParser() = default;

		virtual Model::Node::Ptr Parse(const std::string &response) = 0;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_RESPONSE_PARSER_INTERFACE_H__
