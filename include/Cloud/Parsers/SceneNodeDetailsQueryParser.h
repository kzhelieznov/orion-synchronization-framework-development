//------------------------------------------------------------
// Name: SceneNodeDetailsQueryParser.h
//
// Description: Header for SceneNodeDetailsQueryParser class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_SCENE_NODE_DETAILS_QUERY_H__
#define __HEXAGON_ORION_CLOUD_PARSER_SCENE_NODE_DETAILS_QUERY_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class SceneNodeDetailsQueryParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<SceneNodeDetailsQueryParser>;
	public:
		~SceneNodeDetailsQueryParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		SceneNodeDetailsQueryParser();
		SceneNodeDetailsQueryParser(const SceneNodeDetailsQueryParser&) = delete;
		SceneNodeDetailsQueryParser &operator=(const SceneNodeDetailsQueryParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_SCENE_NODE_DETAILS_QUERY_H__

