//------------------------------------------------------------
// Name: CreateMutationParser.h
//
// Description: Header for CreateMutationParser class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_CREATE_MUTATION_H__
#define __HEXAGON_ORION_CLOUD_PARSER_CREATE_MUTATION_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class CreateMutationParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<CreateMutationParser>;
	public:
		~CreateMutationParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		CreateMutationParser();
		CreateMutationParser(const CreateMutationParser&) = delete;
		CreateMutationParser &operator=(const CreateMutationParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_CREATE_MUTATION_H__

