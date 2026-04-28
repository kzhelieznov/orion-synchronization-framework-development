//------------------------------------------------------------
// Name: SetupMetadataDeserializer.cpp
//
// Description: SetupMetadataDeserializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Uuid.h"
#include "Base/Logger.h"
#include "Helpers/Json.h"
#include "Helpers/MathTypes.h"

#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudSetup.h"
#include "Cloud/Model/TargetData.h"
#include "Cloud/Model/CustomMetadata/Common/CommonDeserializers.h"
#include "Cloud/Model/CustomMetadata/Common/ThumbnailMetadata.h"
#include "Cloud/Model/CustomMetadata/SetupMetadata.h"
#include "Cloud/Model/CustomMetadata/SetupMetadataDeserializer.h"

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	struct SetupMetadataDeserializer::Impl
	{
		Impl()
		{

		}

		static TargetData TargetDataFromJsonThrow(const Helpers::Json::Reader &reader)
		{
			TargetData res;

			res.m_name = reader.ReadObjectThrow<std::string>(Target::kName);
			res.m_position = reader.ReadObjectThrow<Base::Vertex>(Target::kPosition);
			res.m_referencingObjectId = reader.ReadObjectThrow<Base::Uuid>(Target::kReferencingObjectId);
			res.m_height = reader.ReadObjectThrow<double>(Target::kHeight);
			res.m_weight = reader.ReadObjectThrow<double>(Target::kWeight);
			res.m_type = reader.ReadObjectThrow<TargetData::TargetType>(Target::kType);
			res.m_controlPointId = reader.ReadObjectThrow<Base::Uuid>(Target::kControlPointId);
			res.m_traversing = reader.ReadObjectThrow<TargetData::TraversingType>(Target::kTraversing);
			res.m_isFit = reader.ReadObjectThrow<bool>(Target::kIsFit);
			res.m_role = reader.ReadObjectThrow<TargetData::TargetRole>(Target::kRole);

			return res;
		}

		void Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData)
		{
			auto &cloudSetup = static_cast<CloudSetup &>(destination);
			const auto jsonObject = nlohmann::json::from_bson(jsonData);
			Helpers::Json::Reader reader{ jsonObject };

			try
			{
				std::string owner = reader.ReadObjectThrow<std::string>(kOwner);
				std::string remoteIdStr = reader.ReadObjectThrow<std::string>(kRemoteId);
				std::string folderId = reader.ReadObjectThrow<std::string>(kFolderId);
				bool isFixed = reader.ReadObjectThrow<bool>(kIsFixed);
				double instrumentHeight = reader.ReadObjectThrow<double>(kInstrumentHeight);
				std::string knownPoint = reader.ReadObjectThrow<std::string>(kKnownPoint);

				CloudSetup::SensorInfo sensorInfoObj;
				{
					auto sensorInfoJson = reader.ReadObjectThrow(kSensorInfo);
					Helpers::Json::Reader sensorInfoReader{ sensorInfoJson };

					sensorInfoObj.m_scannerType = sensorInfoReader.ReadObjectThrow<std::string>(SensorInfo::kScannerType);
					sensorInfoObj.m_serialNumber = sensorInfoReader.ReadObjectThrow<std::string>(SensorInfo::kSerialNumber);
					sensorInfoObj.m_hardwareVersion = sensorInfoReader.ReadObjectThrow<std::string>(SensorInfo::kHardwareVersion);
					sensorInfoObj.m_firmwareVersion = sensorInfoReader.ReadObjectThrow<std::string>(SensorInfo::kFirmwareVersion);
					sensorInfoObj.m_publishingApplication = sensorInfoReader.ReadObjectThrow<std::string>(SensorInfo::kPublishingApplication);
					sensorInfoObj.m_publishingApplicationVersion = sensorInfoReader.ReadObjectThrow<std::string>(SensorInfo::kPublishingApplicationVersion);
				}

				CloudSetup::SensorData sensorDataObj;
				{
					auto sensorDataJson = reader.ReadObjectThrow(kSensorData);
					Helpers::Json::Reader sensorDataReader{ sensorDataJson };

					sensorDataObj.m_gnssData.m_altitude = sensorDataReader.ReadObjectThrow<double>(SensorData::kGnssAltitude);
					sensorDataObj.m_gnssData.m_hdop = sensorDataReader.ReadObjectThrow<double>(SensorData::kGnssHDOP);
					sensorDataObj.m_gnssData.m_latitude = sensorDataReader.ReadObjectThrow<double>(SensorData::kGnssLatitude);
					sensorDataObj.m_gnssData.m_longitude = sensorDataReader.ReadObjectThrow<double>(SensorData::kGnssLongitude);
					sensorDataObj.m_gnssData.m_gGAMessage = sensorDataReader.ReadObjectThrow<std::string>(SensorData::kGnssGGAMessage);
					sensorDataObj.m_compassData.m_angle = sensorDataReader.ReadObjectThrow<double>(SensorData::kCompassAngle);
					sensorDataObj.m_compassData.m_accuracy = sensorDataReader.ReadObjectThrow<int>(SensorData::kCompassAccuracy);
				}

				CloudSetup::VisData visDataObj;
				{
					auto visDataJson = reader.ReadObjectThrow(kVisData);
					Helpers::Json::Reader visDataReader{ visDataJson };

					visDataObj.m_deltaPose = visDataReader.ReadObjectThrow<Helpers::Math::Matrix4d>(VisData::kDeltaPose);
					visDataObj.m_sourceSetup = visDataReader.ReadObjectThrow<std::string>(VisData::kSourceSetup);
				}

				if (auto thumbnailJson = reader.ReadObject(Thumbnail::kThumbnail))
				{
					Helpers::Json::Reader thumbnailReader{ *thumbnailJson };
					cloudSetup.SetThumbnailProperties(ThumbnailFromJsonThrow(thumbnailReader));
				}

				auto targetsObj = reader
					.ReadAssocMapObjectThrow<Base::Uuid, TargetData>(kTargets,
						[](const std::string& key, const Helpers::Json::Reader &reader) -> std::pair<Base::Uuid, TargetData>
						{
							TargetData result = TargetDataFromJsonThrow(reader);
							return std::make_pair(Base::Uuid(key), result);
						});

				cloudSetup.SetOwner(owner);
				cloudSetup.SetRemoteId(owner, Base::Uuid(remoteIdStr));
				cloudSetup.SetAssetFolderId(folderId);
				cloudSetup.SetSensorInfo(sensorInfoObj);
				cloudSetup.SetSensorData(sensorDataObj);
				cloudSetup.SetVisData(visDataObj);
				cloudSetup.SetFixed(isFixed);
				cloudSetup.SetInstrumentHeight(instrumentHeight);
				cloudSetup.SetKnownPoint(knownPoint);
				cloudSetup.SetTargets(std::move(targetsObj));
			}
			catch (const Helpers::Json::JsonException &e)
			{
				const std::string errorMsg = std::format("[SetupMetadataDeserializer] Invalid JSON data: '{}' key not found", e.GetField());
				Base::Logger::Log(Base::LogLevel::Warning, errorMsg);
				throw std::runtime_error(errorMsg);
			}
		}

	};

	SetupMetadataDeserializer::SetupMetadataDeserializer() : m_pImpl(std::make_unique<Impl>())
	{
	}

	SetupMetadataDeserializer::~SetupMetadataDeserializer() = default;

	SetupMetadataDeserializer::Ptr SetupMetadataDeserializer::Create()
	{
		return Ptr(new SetupMetadataDeserializer());
	}

	void SetupMetadataDeserializer::Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData)
	{
		return m_pImpl->Deserialize(destination, jsonData);
	}
}
