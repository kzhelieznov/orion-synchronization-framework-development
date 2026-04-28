//------------------------------------------------------------
// Name: SceneNodeCommonParser.h
//
// Description: SceneNodeCommonParser header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_SCENE_NODE_COMMON_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_SCENE_NODE_COMMON_PARSER_H__

#include "Cloud/Model/Node.h"
#include "IInternalParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class SceneNodeCommonParser : public IInternalParser
	{
		using Ptr = std::shared_ptr<SceneNodeCommonParser>;
	public:
		~SceneNodeCommonParser();

		static Ptr Create();

		Model::Node &Parse(const nlohmann::json &object, Model::Node &node) override;

	private:
		SceneNodeCommonParser();
		SceneNodeCommonParser(const SceneNodeCommonParser&) = delete;
		SceneNodeCommonParser &operator=(const SceneNodeCommonParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_SCENE_NODE_COMMON_PARSER_H__
