//------------------------------------------------------------
// Name: SetupMetadataSerializer.cpp
//
// Description: SetupMetadataSerializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Helpers/Json.h"
#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudSetup.h"
#include "Cloud/Model/TargetData.h"
#include "Cloud/Model/CustomMetadata/Common/CommonSerializers.h"
#include "Cloud/Model/CustomMetadata/Common/ThumbnailMetadata.h"
#include "Cloud/Model/CustomMetadata/SetupMetadataSerializer.h"
#include "Cloud/Model/CustomMetadata/SetupMetadata.h"
#include <nlohmann/json.hpp>

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	struct SetupMetadataSerializer::Impl
	{
		Impl()
		{

		}

		static nlohmann::json ToJson(const Cloud::Model::TargetData &targetObj)
		{
			nlohmann::json target;

			target[Target::kName] = Helpers::Json::ToJson(targetObj.m_name);
			target[Target::kPosition] = Helpers::Json::ToJson(targetObj.m_position);
			target[Target::kReferencingObjectId] = Helpers::Json::ToJson(targetObj.m_referencingObjectId);
			target[Target::kHeight] = Helpers::Json::ToJson(targetObj.m_height);
			target[Target::kWeight] = Helpers::Json::ToJson(targetObj.m_weight);
			target[Target::kType] = Helpers::Json::ToJson(targetObj.m_type);
			target[Target::kControlPointId] = Helpers::Json::ToJson(targetObj.m_controlPointId);
			target[Target::kTraversing] = Helpers::Json::ToJson(targetObj.m_traversing);
			target[Target::kIsFit] = Helpers::Json::ToJson(targetObj.m_isFit);
			target[Target::kRole] = Helpers::Json::ToJson(targetObj.m_role);

			return target;
		}

		inline nlohmann::json ToJson(const CloudSetup::SensorInfo &sensorInfoObj)
		{
			nlohmann::json sensorInfo;
			sensorInfo[SensorInfo::kScannerType] = sensorInfoObj.m_scannerType;
			sensorInfo[SensorInfo::kSerialNumber] = sensorInfoObj.m_serialNumber;
			sensorInfo[SensorInfo::kHardwareVersion] = sensorInfoObj.m_hardwareVersion;
			sensorInfo[SensorInfo::kFirmwareVersion] = sensorInfoObj.m_firmwareVersion;
			sensorInfo[SensorInfo::kPublishingApplication] = sensorInfoObj.m_publishingApplication;
			sensorInfo[SensorInfo::kPublishingApplicationVersion] = sensorInfoObj.m_publishingApplicationVersion;
			return sensorInfo;
		}

		inline nlohmann::json ToJson(const CloudSetup::SensorData &sensorDataObj)
		{
			nlohmann::json sensorData;
			sensorData[SensorData::kGnssAltitude] = sensorDataObj.m_gnssData.m_altitude;
			sensorData[SensorData::kGnssHDOP] = sensorDataObj.m_gnssData.m_hdop;
			sensorData[SensorData::kGnssLatitude] = sensorDataObj.m_gnssData.m_latitude;
			sensorData[SensorData::kGnssLongitude] = sensorDataObj.m_gnssData.m_longitude;
			sensorData[SensorData::kGnssGGAMessage] = sensorDataObj.m_gnssData.m_gGAMessage;
			sensorData[SensorData::kCompassAngle] = sensorDataObj.m_compassData.m_angle;
			sensorData[SensorData::kCompassAccuracy] = sensorDataObj.m_compassData.m_accuracy;
			return sensorData;
		}

		inline nlohmann::json ToJson(const CloudSetup::VisData &visDataObj)
		{
			nlohmann::json visData;
			visData[VisData::kDeltaPose] = Helpers::Json::ToJson(visDataObj.m_deltaPose);
			visData[VisData::kSourceSetup] = visDataObj.m_sourceSetup.ToString();
			return visData;
		}

		std::string Serialize(const CloudObject &cloudObject)
		{
			const auto &cloudSetup = static_cast<const CloudSetup &>(cloudObject);

			nlohmann::json jsonObject;
			jsonObject[kOwner] = cloudSetup.GetOwner();
			jsonObject[kRemoteId] = cloudSetup.GetOwnedRemoteId().ToString();
			jsonObject[kFolderId] = cloudSetup.GetAssetFolderId().ToString();
			jsonObject[kIsFixed] = cloudSetup.IsFixed();
			jsonObject[kInstrumentHeight] = cloudSetup.GetInstrumentHeight();
			jsonObject[kKnownPoint] = cloudSetup.GetKnownPoint().ToString();
			//jsonObject[kFinalized] = cloudSetup.IsFinalized();

			jsonObject[kSensorInfo] = ToJson(cloudSetup.GetSensorInfo());
			jsonObject[kSensorData] = ToJson(cloudSetup.GetSensorData());
			jsonObject[kVisData] = ToJson(cloudSetup.GetVisData());
			jsonObject[Thumbnail::kThumbnail] = CustomMetadata::ToJson(cloudSetup.GetThumbnailProperties());
			jsonObject[kTargets] = Helpers::Json::ToJsonAssocMap(cloudSetup.GetTargets(), ToJson);

			return jsonObject.dump();
		}

	};

	SetupMetadataSerializer::SetupMetadataSerializer() : m_pImpl(std::make_unique<Impl>())
	{
	}

	SetupMetadataSerializer::~SetupMetadataSerializer() = default;

	SetupMetadataSerializer::Ptr SetupMetadataSerializer::Create()
	{
		return Ptr(new SetupMetadataSerializer());
	}

	std::string SetupMetadataSerializer::Serialize(const CloudObject &cloudObject)
	{
		return m_pImpl->Serialize(cloudObject);
	}
}
