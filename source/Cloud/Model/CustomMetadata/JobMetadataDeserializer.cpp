//------------------------------------------------------------
// Name: JobMetadataDeserializer.cpp
//
// Description: JobMetadataDeserializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Uuid.h"
#include "Base/Logger.h"
#include "Helpers/Json.h"

#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/ControlPointData.h"
#include "Cloud/Model/CustomMetadata/JobMetadataDeserializer.h"
#include "Cloud/Model/CustomMetadata/JobMetadata.h"
#include "Cloud/Model/CustomMetadata/Common/CommonDeserializers.h"

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	struct JobMetadataDeserializer::Impl
	{
		Impl()
		{

		}

		inline Model::ControlPointData ControlPointDataFromJsonThrow(const Helpers::Json::Reader &reader)
		{
			Model::ControlPointData res;

			res.m_id = reader.ReadObjectThrow<Base::Uuid>(ControlPoint::kId);
			res.m_name = reader.ReadObjectThrow<std::string>(ControlPoint::kName);
			res.m_position = reader.ReadObjectThrow<Helpers::Math::Vector3d>(ControlPoint::kPosition);

			return res;
		}

		void Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData)
		{
			auto &cloudJob = static_cast<CloudJob &>(destination);
			const auto jsonObject = nlohmann::json::from_bson(jsonData);
			Helpers::Json::Reader reader{ jsonObject };

			try
			{
				auto controlPoints = reader
					.ReadArrayObjectThrow<Model::ControlPointData>(kControlPoints,
						[this](const Helpers::Json::Reader &cpReader) -> Model::ControlPointData
						{
							return ControlPointDataFromJsonThrow(cpReader);
						});

				auto contributors = reader.ReadArrayObjectThrow<std::pair<Base::Uuid, JobProperties>>(kContributors,
					[](const Helpers::Json::Reader &contributorsReader) -> std::pair<Base::Uuid, JobProperties>
					{
						JobProperties properties;

						auto remoteId = contributorsReader.ReadObjectThrow<Base::Uuid>(kRemoteId);
						properties.m_name = contributorsReader.ReadObjectThrow<std::string>(kName);
						properties.m_description = contributorsReader.ReadObjectThrow<std::string>(kDescription);
						properties.m_scannerSerialNumber = contributorsReader.ReadObjectThrow<std::string>(kScannerSerialNumber);
						properties.m_folderId = contributorsReader.ReadObjectThrow<Base::Uuid>(kFolderId);
						properties.m_locationAddress = contributorsReader.ReadObjectThrow<std::string>(kLocationAddress);
						properties.m_hasGeoreferencingData = contributorsReader.ReadObjectThrow<bool>(kHasGeoreferencingData);

						{
							auto geopointJson = contributorsReader.ReadObjectThrow(kLocationGeopoint);
							Helpers::Json::Reader geopointReader{ geopointJson };
							properties.m_locationGeopoint.x = geopointReader.ReadObjectThrow<double>(kX);
							properties.m_locationGeopoint.y = geopointReader.ReadObjectThrow<double>(kY);
						}

						if (auto thumbnailJson = contributorsReader.ReadObject(Thumbnail::kThumbnail))
						{
							Helpers::Json::Reader thumbnailReader{ *thumbnailJson };
							properties.m_thumbnail = ThumbnailFromJsonThrow(thumbnailReader);
						}

						return std::make_pair(remoteId, properties);
					});

				Helpers::Math::Vector3d origin = reader.ReadObjectThrow<Helpers::Math::Vector3d>(kOrigin);

				for (const auto &[remoteId, properties] : contributors)
				{
					cloudJob.SetRemoteJobProperties(remoteId, properties);
					cloudJob.SetRemoteId(CloudJob::CreateOwnerIdentifier(properties.m_scannerSerialNumber, remoteId), remoteId);
				}

				cloudJob.SetOrigin(origin);
				cloudJob.SetControlPoints(std::move(controlPoints));
			}
			catch (const Helpers::Json::JsonException &e)
			{
				const std::string errorMsg = std::format("[JobMetadataDeserializer] Invalid JSON data: '{}' key not found", e.GetField());
				Base::Logger::Log(Base::LogLevel::Warning, errorMsg);
				throw std::runtime_error(errorMsg);
			}
		}
	};

	JobMetadataDeserializer::JobMetadataDeserializer() : m_pImpl(std::make_unique<Impl>())
	{
	}

	JobMetadataDeserializer::~JobMetadataDeserializer() = default;

	JobMetadataDeserializer::Ptr JobMetadataDeserializer::Create()
	{
		return Ptr(new JobMetadataDeserializer());
	}

	void JobMetadataDeserializer::Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData)
	{
		return m_pImpl->Deserialize(destination, jsonData);
	}
}
