//------------------------------------------------------------
// Name: CloudSetupSerializer.cpp
//
// Description: CloudSetupSerializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Helpers/Json.h"

#include "Cloud/Model/CloudSetup.h"
#include "Cloud/Model/TargetData.h"
#include "Cloud/Model/Persistence/CloudSetupSerializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"

#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	static nlohmann::json ToJson(const Hexagon::Orion::Cloud::Model::TargetData &targetObj)
	{
		using namespace Hexagon::Orion::Cloud::Model::Persistence;

		nlohmann::json target;

		target[kTargetName] = Helpers::Json::ToJson(targetObj.m_name);
		target[kTargetPosition] = Helpers::Json::ToJson(targetObj.m_position);
		target[kReferencingObjectId] = Helpers::Json::ToJson(targetObj.m_referencingObjectId);
		target[kTargetHeight] = Helpers::Json::ToJson(targetObj.m_height);
		target[kTargetWeight] = Helpers::Json::ToJson(targetObj.m_weight);
		target[kTargetType] = Helpers::Json::ToJson(targetObj.m_type);
		target[kControlPointId] = Helpers::Json::ToJson(targetObj.m_controlPointId);
		target[kTraversing] = Helpers::Json::ToJson(targetObj.m_traversing);
		target[kIsFit] = Helpers::Json::ToJson(targetObj.m_isFit);
		target[kTargetRole] = Helpers::Json::ToJson(targetObj.m_role);

		return target;
	}

	CloudSetupSerializer::Ptr CloudSetupSerializer::Create()
	{
		return std::make_shared<CloudSetupSerializer>();
	}

	std::string CloudSetupSerializer::SerializeToString(const CloudObject &cloudObject)
	{
		const auto &cloudSetup = static_cast<const CloudSetup &>(cloudObject);
		nlohmann::json jsonObject;

		jsonObject[kType] = static_cast<int>(cloudSetup.GetType());
		jsonObject[kId] = cloudSetup.GetId().ToString();
		jsonObject[kLocalId] = cloudSetup.GetLocalId().ToString();
		jsonObject[kOriginalId] = cloudSetup.GetOriginalId().ToString();
		jsonObject[kModificationTime] = cloudSetup.GetModificationTime();
		jsonObject[kCascadeModificationTime] = cloudSetup.GetCascadeModificationTime();
		jsonObject[kName] = cloudSetup.GetName();
		jsonObject[kDescription] = cloudSetup.GetDescription();
		jsonObject[kOwner] = cloudSetup.GetOwner();
		jsonObject[kIsVisible] = cloudSetup.IsVisible();
		jsonObject[kIsDeleted] = cloudSetup.IsDeleted();
		jsonObject[kHasLocalModifications] = cloudSetup.HasLocalModifications();
		jsonObject[kCustomMetadataVersion] = cloudSetup.GetCustomMetadataVersion();
		jsonObject[kCustomMetadataId] = cloudSetup.GetCustomMetadataId().ToString();

		jsonObject[kJobId] = cloudSetup.GetParentJobId().ToString();
		jsonObject[kBundleId] = cloudSetup.GetParentBundleId().ToString();
		jsonObject[kAssetFolderId] = cloudSetup.GetAssetFolderId().ToString();
		jsonObject[kKnownPoint] = cloudSetup.GetKnownPoint().ToString();
		jsonObject[kIsFixed] = cloudSetup.IsFixed();
		jsonObject[kInstrumentHeight] = cloudSetup.GetInstrumentHeight();

		jsonObject[kRemoteIds] = Helpers::Json::ToJsonAssocMap(cloudSetup.GetRemoteIds());
		jsonObject[kTagIds] = Helpers::Json::ToJsonArray(cloudSetup.GetTagIds());
		jsonObject[kScanIds] = Helpers::Json::ToJsonArray(cloudSetup.GetScanIds());

		jsonObject[kPosition] = Helpers::Json::ToJson(cloudSetup.GetPosition());
		jsonObject[kRotation] = Helpers::Json::ToJson(cloudSetup.GetRotation());
		jsonObject[kScale] = Helpers::Json::ToJson(cloudSetup.GetScale());

		{
			const auto &sensorInfo = cloudSetup.GetSensorInfo();
			jsonObject[kSensorInfo] = {
				{kScannerType, sensorInfo.m_scannerType},
				{kSerialNumber, sensorInfo.m_serialNumber},
				{kHardwareVersion, sensorInfo.m_hardwareVersion},
				{kFirmwareVersion, sensorInfo.m_firmwareVersion},
				{kPublishingApplication, sensorInfo.m_publishingApplication},
				{kPublishingApplicationVersion, sensorInfo.m_publishingApplicationVersion}
			};
		}

		{
			const auto &sensorData = cloudSetup.GetSensorData();
			jsonObject[kSensorData] = {
				{kCompassData, {
					{kAngle, sensorData.m_compassData.m_angle},
					{kAccuracy, sensorData.m_compassData.m_accuracy}
				}},
				{kGnssData, {
					{kLatitude, sensorData.m_gnssData.m_latitude},
					{kLongitude, sensorData.m_gnssData.m_longitude},
					{kAltitude, sensorData.m_gnssData.m_altitude},
					{kHdop, sensorData.m_gnssData.m_hdop},
					{kGGAMessage, sensorData.m_gnssData.m_gGAMessage}
				}}
			};
		}

		{
			const auto &visData = cloudSetup.GetVisData();
			jsonObject[kVisData] = {
				{kDeltaPose, Helpers::Json::ToJson(visData.m_deltaPose)},
				{kSourceSetup, visData.m_sourceSetup.ToString()}
			};
		}

		{
			const auto &thumbnail = cloudSetup.GetThumbnailProperties();
			jsonObject[kThumbnailProperties] = {
				{kId, thumbnail.m_id.ToString()},
				{kName, thumbnail.m_name},
				{kLastModificationTime, thumbnail.m_lastModificationTime}
			};
		}

		jsonObject[kTargets] = Helpers::Json::ToJsonAssocMap(cloudSetup.GetTargets(), ToJson);

		const int indent = 4;
		return jsonObject.dump(indent);
	}

	bool CloudSetupSerializer::SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath)
	{
		try
		{
			std::string jsonString = SerializeToString(cloudObject);
			std::ofstream file(filePath);
			if (!file.is_open())
			{
				Base::Logger::Log(Base::LogLevel::Error, "Failed to open file for writing: {}", filePath.string());
				return false;
			}
			file << jsonString;
			file.close();
			return true;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to serialize CloudSetup to file: {}", e.what());
			return false;
		}
	}
}
