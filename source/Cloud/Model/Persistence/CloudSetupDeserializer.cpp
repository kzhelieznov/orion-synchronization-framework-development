//------------------------------------------------------------
// Name: CloudSetupDeserializer.cpp
//
// Description: CloudSetupDeserializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Base/Uuid.h"
#include "Helpers/Json.h"

#include "Cloud/Model/CloudSetup.h"
#include "Cloud/Model/TargetData.h"
#include "Cloud/Model/Persistence/CloudSetupDeserializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"

#include <fstream>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	static TargetData TargetDataFromJsonThrow(const Helpers::Json::Reader &reader)
	{
		TargetData res;

		res.m_name = reader.ReadObjectThrow<std::string>(kTargetName);
		res.m_position = reader.ReadObjectThrow<Hexagon::Orion::Base::Vertex>(kTargetPosition);
		res.m_referencingObjectId = reader.ReadObjectThrow<Hexagon::Orion::Base::Uuid>(kReferencingObjectId);
		res.m_height = reader.ReadObjectThrow<double>(kTargetHeight);
		res.m_weight = reader.ReadObjectThrow<double>(kTargetWeight);
		res.m_type = reader.ReadObjectThrow<TargetData::TargetType>(kTargetType);
		res.m_controlPointId = reader.ReadObjectThrow<Hexagon::Orion::Base::Uuid>(kControlPointId);
		res.m_traversing = reader.ReadObjectThrow<TargetData::TraversingType>(kTraversing);
		res.m_isFit = reader.ReadObjectThrow<bool>(kIsFit);
		res.m_role = reader.ReadObjectThrow<TargetData::TargetRole>(kTargetRole);

		return res;
	}

	CloudSetupDeserializer::Ptr CloudSetupDeserializer::Create()
	{
		return std::make_shared<CloudSetupDeserializer>();
	}

	std::shared_ptr<CloudObject> CloudSetupDeserializer::DeserializeFromString(const std::string &jsonString)
	{
		try
		{
			nlohmann::json jsonObject = nlohmann::json::parse(jsonString);
			Helpers::Json::Reader reader{ jsonObject };

			auto cloudSetup = std::make_shared<CloudSetup>();

			cloudSetup->SetId(Base::Uuid(reader.ReadObjectThrow<std::string>(kId)));
			cloudSetup->SetLocalId(Base::Uuid(reader.ReadObjectThrow<std::string>(kLocalId)));
			cloudSetup->SetOriginalId(Base::Uuid(reader.ReadObjectThrow<std::string>(kOriginalId)));
			cloudSetup->SetModificationTime(reader.ReadObjectThrow<uint64_t>(kModificationTime));
			cloudSetup->SetCascadeModificationTime(reader.ReadObjectThrow<uint64_t>(kCascadeModificationTime));
			cloudSetup->SetName(reader.ReadObjectThrow<std::string>(kName));
			cloudSetup->SetDescription(reader.ReadObjectThrow<std::string>(kDescription));
			cloudSetup->SetOwner(reader.ReadObjectThrow<std::string>(kOwner));
			cloudSetup->SetVisible(reader.ReadObjectThrow<bool>(kIsVisible));
			cloudSetup->SetDeleted(reader.ReadObjectThrow<bool>(kIsDeleted));
			cloudSetup->SetHasLocalModifications(reader.ReadObjectThrow<bool>(kHasLocalModifications));
			cloudSetup->SetCustomMetadataVersion(reader.ReadObjectThrow<int>(kCustomMetadataVersion));
			cloudSetup->SetCustomMetadataId(Base::Uuid(reader.ReadObjectThrow<std::string>(kCustomMetadataId)));

			cloudSetup->SetParentJobId(Base::Uuid(reader.ReadObjectThrow<std::string>(kJobId)));
			cloudSetup->SetParentBundleId(Base::Uuid(reader.ReadObjectThrow<std::string>(kBundleId)));
			cloudSetup->SetAssetFolderId(Base::Uuid(reader.ReadObjectThrow<std::string>(kAssetFolderId)));
			cloudSetup->SetKnownPoint(Base::Uuid(reader.ReadObjectThrow<std::string>(kKnownPoint)));
			cloudSetup->SetFixed(reader.ReadObjectThrow<bool>(kIsFixed));
			cloudSetup->SetInstrumentHeight(reader.ReadObjectThrow<double>(kInstrumentHeight));

			auto remoteIds = reader.ReadAssocMapObject<std::string, Base::Uuid, Helpers::Json::Reader::ErrorFlow::Skip>(kRemoteIds,
				[](const std::string& key, const Helpers::Json::Reader &itemReader) -> std::optional<std::pair<std::string, Base::Uuid>>
				{
					if (auto value = itemReader.Read<Base::Uuid>())
					{
						return std::make_pair(key, *value);
					}
					return std::nullopt;
				}).value_or(std::unordered_map<std::string, Base::Uuid>{});

			cloudSetup->SetRemoteIds(std::move(remoteIds));

			auto tagIds = reader
				.ReadArrayObject<Base::Uuid, Helpers::Json::Reader::ErrorFlow::Skip>(
					kTagIds, Helpers::Json::Reader::ReadStatic<Base::Uuid>)
				.value_or(std::vector<Base::Uuid>{});

			cloudSetup->SetTagIds(std::move(tagIds));

			auto scanIds = reader
				.ReadArrayObject<Base::Uuid, Helpers::Json::Reader::ErrorFlow::Skip>(
					kScanIds, Helpers::Json::Reader::ReadStatic<Base::Uuid>)
				.value_or(std::vector<Base::Uuid>{});

			cloudSetup->SetScanIds(std::move(scanIds));

			if (auto position = reader.ReadObject<Helpers::Math::Vector3d>(kPosition))
			{
				cloudSetup->SetPosition(*position);
			}

			if (auto rotation = reader.ReadObject<Helpers::Math::Vector3d>(kRotation))
			{
				cloudSetup->SetRotation(*rotation);
			}

			if (auto scale = reader.ReadObject<Helpers::Math::Vector3d>(kScale))
			{
				cloudSetup->SetScale(*scale);
			}

			{
				CloudSetup::SensorInfo sensorInfo;
				nlohmann::json sensorInfoJson = reader.ReadObjectThrow(kSensorInfo);
				Helpers::Json::Reader sensorInfoReader{ sensorInfoJson };

				sensorInfo.m_scannerType = sensorInfoReader.ReadObjectThrow<std::string>(kScannerType);
				sensorInfo.m_serialNumber = sensorInfoReader.ReadObjectThrow<std::string>(kSerialNumber);
				sensorInfo.m_hardwareVersion = sensorInfoReader.ReadObjectThrow<std::string>(kHardwareVersion);
				sensorInfo.m_firmwareVersion = sensorInfoReader.ReadObjectThrow<std::string>(kFirmwareVersion);
				sensorInfo.m_publishingApplication = sensorInfoReader.ReadObjectThrow<std::string>(kPublishingApplication);
				sensorInfo.m_publishingApplicationVersion = sensorInfoReader.ReadObjectThrow<std::string>(kPublishingApplicationVersion);

				cloudSetup->SetSensorInfo(sensorInfo);
			}

			{
				CloudSetup::SensorData sensorData;
				nlohmann::json sensorDataJson = reader.ReadObjectThrow(kSensorData);
				Helpers::Json::Reader sensorDataReader{ sensorDataJson };

				{
					nlohmann::json compassJson = sensorDataReader.ReadObjectThrow(kCompassData);
					Helpers::Json::Reader compassReader{ compassJson };
					sensorData.m_compassData.m_angle = compassReader.ReadObjectThrow<double>(kAngle);
					sensorData.m_compassData.m_accuracy = compassReader.ReadObjectThrow<int>(kAccuracy);
				}

				{
					nlohmann::json gnssJson = sensorDataReader.ReadObjectThrow(kGnssData);
					Helpers::Json::Reader gnssReader{ gnssJson };
					sensorData.m_gnssData.m_latitude = gnssReader.ReadObjectThrow<double>(kLatitude);
					sensorData.m_gnssData.m_longitude = gnssReader.ReadObjectThrow<double>(kLongitude);
					sensorData.m_gnssData.m_altitude = gnssReader.ReadObjectThrow<double>(kAltitude);
					sensorData.m_gnssData.m_hdop = gnssReader.ReadObjectThrow<double>(kHdop);
					sensorData.m_gnssData.m_gGAMessage = gnssReader.ReadObjectThrow<std::string>(kGGAMessage);
				}

				cloudSetup->SetSensorData(sensorData);
			}

			{
				CloudSetup::VisData visData;
				nlohmann::json visDataJson = reader.ReadObjectThrow(kVisData);
				Helpers::Json::Reader visDataReader{ visDataJson };

				visData.m_deltaPose = visDataReader.ReadObjectThrow<Helpers::Math::Matrix4d>(kDeltaPose);
				visData.m_sourceSetup = Base::Uuid(visDataReader.ReadObjectThrow<std::string>(kSourceSetup));

				cloudSetup->SetVisData(visData);
			}

			{
				Cloud::Model::ThumbnailProperties thumbnail;
				nlohmann::json thumbnailJson = reader.ReadObjectThrow(kThumbnailProperties);
				Helpers::Json::Reader thumbnailReader{ thumbnailJson };

				thumbnail.m_id = Base::Uuid(thumbnailReader.ReadObjectThrow<std::string>(kId));
				thumbnail.m_name = thumbnailReader.ReadObjectThrow<std::string>(kName);
				thumbnail.m_lastModificationTime = thumbnailReader.ReadObjectThrow<uint64_t>(kLastModificationTime);
				cloudSetup->SetThumbnailProperties(thumbnail);
			}

			auto targets = reader
				.ReadAssocMapObjectThrow<Base::Uuid, TargetData>(kTargets,
					[](const std::string& key, const Helpers::Json::Reader &reader) -> std::pair<Base::Uuid, TargetData>
					{
						TargetData result = TargetDataFromJsonThrow(reader);
						return std::make_pair(Base::Uuid(key), result);
					});

			cloudSetup->SetTargets(std::move(targets));

			return cloudSetup;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudSetup: {}", e.what());
			return nullptr;
		}
	}

	std::shared_ptr<CloudObject> CloudSetupDeserializer::DeserializeFromFile(const std::filesystem::path &filePath)
	{
		try
		{
			std::ifstream file(filePath);
			if (!file.is_open())
			{
				Base::Logger::Log(Base::LogLevel::Error, "Failed to open file for reading: {}", filePath.string());
				return nullptr;
			}
			std::string jsonString((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
			file.close();
			return DeserializeFromString(jsonString);
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudSetup from file: {}", e.what());
			return nullptr;
		}
	}
}
