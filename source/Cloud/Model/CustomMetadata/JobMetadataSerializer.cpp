//------------------------------------------------------------
// Name: JobMetadataSerializer.cpp
//
// Description: JobMetadataSerializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Helpers/Json.h"

#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/ControlPointData.h"
#include "Cloud/Model/CustomMetadata/Common/CommonSerializers.h"
#include "Cloud/Model/CustomMetadata/Common/ThumbnailMetadata.h"
#include "Cloud/Model/CustomMetadata/JobMetadataSerializer.h"
#include "Cloud/Model/CustomMetadata/JobMetadata.h"

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	struct JobMetadataSerializer::Impl
	{
		Impl()
		{

		}

		static nlohmann::json ToJson(const Model::ControlPointData &data)
		{
			nlohmann::json json;

			json[ControlPoint::kId] = Helpers::Json::ToJson(data.m_id);
			json[ControlPoint::kName] = Helpers::Json::ToJson(data.m_name);
			json[ControlPoint::kPosition] = Helpers::Json::ToJson(data.m_position);

			return json;
		}

		inline nlohmann::json ToJson(const Helpers::Math::Vector2d &geopoint)
		{
			nlohmann::json jsonObject;
			jsonObject[kX] = geopoint.x;
			jsonObject[kY] = geopoint.y;
			return jsonObject;
		}

		inline nlohmann::json ToJson(const Base::Uuid &remoteJobId, const JobProperties &properties)
		{
			nlohmann::json remoteJobProperties;
			remoteJobProperties[kRemoteId] = Helpers::Json::ToJson(remoteJobId);
			remoteJobProperties[kName] = properties.m_name;
			remoteJobProperties[kDescription] = properties.m_description;
			remoteJobProperties[kScannerSerialNumber] = properties.m_scannerSerialNumber;
			remoteJobProperties[kFolderId] = Helpers::Json::ToJson(properties.m_folderId);
			remoteJobProperties[Thumbnail::kThumbnail] = CustomMetadata::ToJson(properties.m_thumbnail);
			remoteJobProperties[kLocationAddress] = properties.m_locationAddress;
			remoteJobProperties[kLocationGeopoint] = ToJson(properties.m_locationGeopoint);
			remoteJobProperties[kHasGeoreferencingData] = properties.m_hasGeoreferencingData;
			return remoteJobProperties;
		}

		std::string Serialize(const CloudObject &cloudObject)
		{
			const auto &cloudJob = static_cast<const CloudJob &>(cloudObject);

			nlohmann::json jsonObject;
			nlohmann::json contributors = nlohmann::json::array();
			for (const auto &remoteJobId : cloudJob.GetRemoteJobIds())
			{
				try
				{
					const auto &properties = cloudJob.GetRemoteJobProperties(remoteJobId);
					contributors.push_back(ToJson(remoteJobId, properties));
				}
				catch (const std::exception &)
				{
					Base::Logger::Log(Base::LogLevel::Warning, "Failed to get remote job properties for job ID: " + remoteJobId.ToString());
				}
			}
			jsonObject[kContributors] = contributors;
			jsonObject[kOrigin] = Helpers::Json::ToJson(cloudJob.GetOrigin());

			jsonObject[kControlPoints] = Helpers::Json::ToJsonArray(cloudJob.GetControlPoints(), ToJson);

			return jsonObject.dump();
		}

	};

	JobMetadataSerializer::JobMetadataSerializer() : m_pImpl(std::make_unique<Impl>())
	{
	}

	JobMetadataSerializer::~JobMetadataSerializer() = default;

	JobMetadataSerializer::Ptr JobMetadataSerializer::Create()
	{
		return Ptr(new JobMetadataSerializer());
	}

	std::string JobMetadataSerializer::Serialize(const CloudObject &cloudObject)
	{
		return m_pImpl->Serialize(cloudObject);
	}
}
