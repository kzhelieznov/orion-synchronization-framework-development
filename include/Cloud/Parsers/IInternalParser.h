//------------------------------------------------------------
// Name: IInternalParser.h
//
// Description: IInternalParser interface
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_INTERNAL_PARSER_INTERFACE_H__
#define __HEXAGON_ORION_CLOUD_PARSER_INTERNAL_PARSER_INTERFACE_H__

#include "Cloud/Model/Node.h"
#include <memory>
#include <nlohmann/json.hpp>

namespace Hexagon::Orion::Cloud::Parser
{
	class IInternalParser
	{
	public:
		using Ptr = std::shared_ptr<IInternalParser>;
		virtual ~IInternalParser() = default;

		virtual Model::Node &Parse(const nlohmann::json &object, Model::Node &node) = 0;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_INTERNAL_PARSER_INTERFACE_H__
