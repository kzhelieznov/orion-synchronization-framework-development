//------------------------------------------------------------
// Name: SceneDetailsQueryParser.h
//
// Description: Header for SceneDetailsQueryParser class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_SCENE_DETAILS_QUERY_H__
#define __HEXAGON_ORION_CLOUD_PARSER_SCENE_DETAILS_QUERY_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class SceneDetailsQueryParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<SceneDetailsQueryParser>;
	public:
		~SceneDetailsQueryParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		SceneDetailsQueryParser();
		SceneDetailsQueryParser(const SceneDetailsQueryParser&) = delete;
		SceneDetailsQueryParser &operator=(const SceneDetailsQueryParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_SCENE_DETAILS_QUERY_H__
