//------------------------------------------------------------
// Name: UploadThumbnailParser.h
//
// Description: Header for UploadThumbnailParser class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_UPLOAD_THUMBNAIL_H__
#define __HEXAGON_ORION_CLOUD_PARSER_UPLOAD_THUMBNAIL_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class UploadThumbnailParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<UploadThumbnailParser>;
	public:
		~UploadThumbnailParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		UploadThumbnailParser();
		UploadThumbnailParser(const UploadThumbnailParser&) = delete;
		UploadThumbnailParser &operator=(const UploadThumbnailParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_UPLOAD_THUMBNAIL_H__

