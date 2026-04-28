//------------------------------------------------------------
// Name: CreateThumbnailParser.h
//
// Description: Header for CreateThumbnailParser class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_CREATE_THUMBNAIL_MUTATION_H__
#define __HEXAGON_ORION_CLOUD_PARSER_CREATE_THUMBNAIL_MUTATION_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class CreateThumbnailParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<CreateThumbnailParser>;
	public:
		~CreateThumbnailParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		CreateThumbnailParser();
		CreateThumbnailParser(const CreateThumbnailParser&) = delete;
		CreateThumbnailParser &operator=(const CreateThumbnailParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_CREATE_THUMBNAIL_MUTATION_H__

