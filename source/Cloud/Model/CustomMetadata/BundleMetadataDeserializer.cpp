//------------------------------------------------------------
// Name: BundleMetadataDeserializer.cpp
//
// Description: BundleMetadataDeserializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Uuid.h"
#include "Base/Logger.h"
#include "Helpers/Json.h"

#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudBundle.h"
#include "Cloud/Model/CustomMetadata/BundleMetadataDeserializer.h"
#include "Cloud/Model/CustomMetadata/BundleMetadata.h"
#include "Cloud/Model/CustomMetadata/Common/CommonDeserializers.h"

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	struct BundleMetadataDeserializer::Impl
	{
		Impl()
		{

		}

		inline CloudBundle::Link LinkFromJsonThrow(const Helpers::Json::Reader &reader)
		{
			CloudBundle::Link linkObj;
			linkObj.m_setupFrom = reader.ReadObjectThrow<Base::Uuid>(Link::kSetupFrom);
			linkObj.m_setupTo = reader.ReadObjectThrow<Base::Uuid>(Link::kSetupTo);
			linkObj.m_linkType = reader.ReadObjectThrow<CloudBundle::Link::Type>(Link::kLinkType);
			linkObj.m_quality = reader.ReadObjectThrow<double>(Link::kQuality);
			linkObj.m_offset = reader.ReadObjectThrow<Helpers::Math::Matrix4d>(Link::kOffset);
			linkObj.m_locked = reader.ReadObjectThrow<bool>(Link::kLocked);
			return linkObj;
		}

		void Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData)
		{
			auto &cloudBundle = static_cast<CloudBundle &>(destination);
			const auto jsonObject = nlohmann::json::from_bson(jsonData);
			Helpers::Json::Reader reader{ jsonObject };

			try
			{
				std::string owner = reader.ReadObjectThrow<std::string>(kOwner);
				Base::Uuid remoteId = reader.ReadObjectThrow<Base::Uuid>(kRemoteId);
				bool requiresAdjustment = reader.ReadObjectThrow<bool>(kRequiresAdjustment);

				cloudBundle.SetOwner(owner);
				cloudBundle.SetRemoteId(owner, remoteId);
				cloudBundle.SetRequiresAdjustment(requiresAdjustment);

				if (auto description = reader.ReadObject<std::string>(kDescription))
				{
					cloudBundle.SetDescription(*description);
				}

				if (auto thumbnailJson = reader.ReadObject(Thumbnail::kThumbnail))
				{
					Helpers::Json::Reader thumbnailReader{ *thumbnailJson };
					cloudBundle.SetThumbnailProperties(ThumbnailFromJsonThrow(thumbnailReader));
				}

				auto links = reader.ReadArrayObjectThrow<CloudBundle::Link>(kLinks,
					[this](const Helpers::Json::Reader &linkReader) -> CloudBundle::Link
					{
						return LinkFromJsonThrow(linkReader);
					});
				for (auto &link : links)
				{
					cloudBundle.AddLink(link);
				}
			}
			catch (const Helpers::Json::JsonException &e)
			{
				const std::string errorMsg = std::format("[BundleMetadataDeserializer] Invalid JSON data: '{}' key not found", e.GetField());
				Base::Logger::Log(Base::LogLevel::Warning, errorMsg);
				throw std::runtime_error(errorMsg);
			}
		}

	};

	BundleMetadataDeserializer::BundleMetadataDeserializer() : m_pImpl(std::make_unique<Impl>())
	{
	}

	BundleMetadataDeserializer::~BundleMetadataDeserializer() = default;

	BundleMetadataDeserializer::Ptr BundleMetadataDeserializer::Create()
	{
		return Ptr(new BundleMetadataDeserializer());
	}

	void BundleMetadataDeserializer::Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData)
	{
		return m_pImpl->Deserialize(destination, jsonData);
	}
}
