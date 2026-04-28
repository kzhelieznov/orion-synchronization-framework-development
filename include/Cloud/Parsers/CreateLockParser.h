//------------------------------------------------------------
// Name: CreateLockParser.h
//
// Description: CreateLockParser header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_CREATE_LOCK_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_CREATE_LOCK_PARSER_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class CreateLockParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<CreateLockParser>;
	public:
		~CreateLockParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		CreateLockParser();
		CreateLockParser(const CreateLockParser&) = delete;
		CreateLockParser &operator=(const CreateLockParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_CREATE_LOCK_PARSER_H__
