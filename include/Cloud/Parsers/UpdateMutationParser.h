//------------------------------------------------------------
// Name: UpdateMutationParser.h
//
// Description: Header for UpdateMutationParser class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_UPDATE_MUTATION_H__
#define __HEXAGON_ORION_CLOUD_PARSER_UPDATE_MUTATION_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class UpdateMutationParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<UpdateMutationParser>;
	public:
		~UpdateMutationParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		UpdateMutationParser();
		UpdateMutationParser(const UpdateMutationParser&) = delete;
		UpdateMutationParser &operator=(const UpdateMutationParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_UPDATE_MUTATION_H__


