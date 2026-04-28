//------------------------------------------------------------
// Name: ThumbnailNode.h
//
// Description: Header for ThumbnailNode class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_THUMBNAIL_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_THUMBNAIL_NODE_H__

#include "Node.h"
#include <string>

namespace Hexagon::Orion::Cloud::Model
{
	class ThumbnailNode : public Node
	{
	public:
		using Ptr = std::unique_ptr<ThumbnailNode>;
		~ThumbnailNode() = default;

		static Ptr Create(const std::string &location, const std::string &uploadUrl, uint64_t signatureValidityTime = 0ULL)
		{
			return Ptr(new ThumbnailNode(location, uploadUrl, signatureValidityTime));
		}

		const std::string &GetLocation() const
		{
			return m_location;
		}

		const std::string &GetUploadUrl() const
		{
			return m_uploadUrl;
		}

		const uint64_t GetSignatureValidityTime() const
		{
			return m_signatureValidityTime;
		}

	protected:
		ThumbnailNode(const std::string &location, const std::string &uploadUrl, uint64_t signatureValidityTime)
			: m_location(location)
			, m_uploadUrl(uploadUrl)
			, m_signatureValidityTime(signatureValidityTime)
		{
			SetType(NodeType::Thumbnail);
		}
	private:
		ThumbnailNode(const ThumbnailNode&) = delete;
		ThumbnailNode &operator=(const ThumbnailNode&) = delete;

		const std::string m_location;
		const std::string m_uploadUrl;
		const uint64_t m_signatureValidityTime;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_THUMBNAIL_NODE_H__
