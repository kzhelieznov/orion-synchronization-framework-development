//------------------------------------------------------------
// Name: SceneLocksParser.h
//
// Description: SceneLocksParser header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_SCENE_LOCKS_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_SCENE_LOCKS_PARSER_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class SceneLocksParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<SceneLocksParser>;
	public:
		~SceneLocksParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		SceneLocksParser();
		SceneLocksParser(const SceneLocksParser&) = delete;
		SceneLocksParser &operator=(const SceneLocksParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_SCENE_LOCKS_PARSER_H__
