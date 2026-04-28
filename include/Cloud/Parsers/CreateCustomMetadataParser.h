//------------------------------------------------------------
// Name: CreateCustomMetadataParser.h
//
// Description: Header for CreateCustomMetadataParser class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_CREATE_CUSTOM_METADATA_H__
#define __HEXAGON_ORION_CLOUD_PARSER_CREATE_CUSTOM_METADATA_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class CreateCustomMetadataParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<CreateCustomMetadataParser>;
	public:
		~CreateCustomMetadataParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		CreateCustomMetadataParser();
		CreateCustomMetadataParser(const CreateCustomMetadataParser&) = delete;
		CreateCustomMetadataParser &operator=(const CreateCustomMetadataParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_CREATE_CUSTOM_METADATA_H__

