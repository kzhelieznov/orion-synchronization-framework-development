//------------------------------------------------------------
// Name: DeleteMutationParser.h
//
// Description: Header for DeleteMutationParser class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_DELETE_MUTATION_H__
#define __HEXAGON_ORION_CLOUD_PARSER_DELETE_MUTATION_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class DeleteMutationParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<DeleteMutationParser>;
	public:
		~DeleteMutationParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		DeleteMutationParser();
		DeleteMutationParser(const DeleteMutationParser&) = delete;
		DeleteMutationParser &operator=(const DeleteMutationParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_DELETE_MUTATION_H__

