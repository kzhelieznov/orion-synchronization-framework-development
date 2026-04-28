//------------------------------------------------------------
// Name: SceneLockOutputParser.h
//
// Description: SceneLockOutputParser header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_SCENE_LOCK_OUTPUT_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_SCENE_LOCK_OUTPUT_PARSER_H__

#include "Cloud/Model/Node.h"
#include "IInternalParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class SceneLockOutputParser : public IInternalParser
	{
		using Ptr = std::shared_ptr<SceneLockOutputParser>;
	public:
		~SceneLockOutputParser();

		static Ptr Create();

		Model::Node &Parse(const nlohmann::json &object, Model::Node &node) override;

	private:
		SceneLockOutputParser();
		SceneLockOutputParser(const SceneLockOutputParser&) = delete;
		SceneLockOutputParser &operator=(const SceneLockOutputParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_SCENE_LOCK_OUTPUT_PARSER_H__
