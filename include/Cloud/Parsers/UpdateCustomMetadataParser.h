//------------------------------------------------------------
// Name: UpdateCustomMetadataParser.h
//
// Description: Header for UpdateCustomMetadataParser class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_UPDATE_CUSTOM_METADATA_H__
#define __HEXAGON_ORION_CLOUD_PARSER_UPDATE_CUSTOM_METADATA_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class UpdateCustomMetadataParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<UpdateCustomMetadataParser>;
	public:
		~UpdateCustomMetadataParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		UpdateCustomMetadataParser();
		UpdateCustomMetadataParser(const UpdateCustomMetadataParser&) = delete;
		UpdateCustomMetadataParser &operator=(const UpdateCustomMetadataParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_UPDATE_CUSTOM_METADATA_H__


