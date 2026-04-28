//------------------------------------------------------------
// Name: BundleMetadataSerializer.cpp
//
// Description: BundleMetadataSerializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Base/Logger.h"
#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudBundle.h"
#include "Cloud/Model/CustomMetadata/BundleMetadataSerializer.h"
#include "Cloud/Model/CustomMetadata/BundleMetadata.h"
#include "Cloud/Model/CustomMetadata/Common/CommonSerializers.h"
#include "Cloud/Model/CustomMetadata/Common/ThumbnailMetadata.h"
#include <nlohmann/json.hpp>


namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	struct BundleMetadataSerializer::Impl
	{
		Impl()
		{

		}

		static nlohmann::json ToJson(const CloudBundle::Link &link)
		{
			nlohmann::json linkJson;
			linkJson[Link::kLinkType] = static_cast<int>(link.m_linkType);
			linkJson[Link::kSetupFrom] = link.m_setupFrom;
			linkJson[Link::kSetupTo] = link.m_setupTo;
			linkJson[Link::kQuality] = link.m_quality;
			linkJson[Link::kOffset] = Helpers::Json::ToJson(link.m_offset);
			linkJson[Link::kLocked] = link.m_locked;
			return linkJson;
		}

		std::string Serialize(const CloudObject &cloudObject)
		{
			const auto &cloudBundle = static_cast<const CloudBundle &>(cloudObject);

			nlohmann::json jsonObject;
			jsonObject[kOwner] = cloudBundle.GetOwner();
			jsonObject[kRemoteId] = cloudBundle.GetOwnedRemoteId().ToString();
			jsonObject[kDescription] = cloudBundle.GetDescription();
			jsonObject[kRequiresAdjustment] = cloudBundle.GetRequiresAdjustment();
			jsonObject[Thumbnail::kThumbnail] = CustomMetadata::ToJson(cloudBundle.GetThumbnailProperties());
			jsonObject[kLinks] = Helpers::Json::ToJsonArray(cloudBundle.GetLinks(), ToJson);

			return jsonObject.dump();
		}

	};

	BundleMetadataSerializer::BundleMetadataSerializer() : m_pImpl(std::make_unique<Impl>())
	{
	}

	BundleMetadataSerializer::~BundleMetadataSerializer() = default;

	BundleMetadataSerializer::Ptr BundleMetadataSerializer::Create()
	{
		return Ptr(new BundleMetadataSerializer());
	}

	std::string BundleMetadataSerializer::Serialize(const CloudObject &cloudObject)
	{
		return m_pImpl->Serialize(cloudObject);
	}
}
