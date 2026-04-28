//------------------------------------------------------------
// Name: ReleaseLockParser.h
//
// Description: ReleaseLockParser header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_RELEASE_LOCK_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_RELEASE_LOCK_PARSER_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class ReleaseLockParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<ReleaseLockParser>;
	public:
		~ReleaseLockParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		ReleaseLockParser();
		ReleaseLockParser(const ReleaseLockParser&) = delete;
		ReleaseLockParser &operator=(const ReleaseLockParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_RELEASE_LOCK_PARSER_H__
