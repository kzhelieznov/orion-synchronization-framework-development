//------------------------------------------------------------
// Name: GetProjectFromSceneQueryParser.h
//
// Description: Header for GetProjectFromSceneQueryParser class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_GET_PROJECT_FROM_SCENE_QUERY_H__
#define __HEXAGON_ORION_CLOUD_PARSER_GET_PROJECT_FROM_SCENE_QUERY_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class GetProjectFromSceneQueryParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<GetProjectFromSceneQueryParser>;
	public:
		~GetProjectFromSceneQueryParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		GetProjectFromSceneQueryParser();
		GetProjectFromSceneQueryParser(const GetProjectFromSceneQueryParser&) = delete;
		GetProjectFromSceneQueryParser &operator=(const GetProjectFromSceneQueryParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_GET_PROJECT_FROM_SCENE_QUERY_H__
