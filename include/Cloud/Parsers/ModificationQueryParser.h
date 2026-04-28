//------------------------------------------------------------
// Name: ModificationQueryParser.h
//
// Description: Header for ModificationQueryParser class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_MODIFICATION_QUERY_H__
#define __HEXAGON_ORION_CLOUD_PARSER_MODIFICATION_QUERY_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class ModificationQueryParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<ModificationQueryParser>;
	public:
		~ModificationQueryParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		ModificationQueryParser();
		ModificationQueryParser(const ModificationQueryParser&) = delete;
		ModificationQueryParser &operator=(const ModificationQueryParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_MODIFICATION_QUERY_H__
