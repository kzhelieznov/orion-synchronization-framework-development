//------------------------------------------------------------
// Name: SetupMetadata.h
//
// Description: Header for SetupMetadata class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SETUP_CUSTOM_METADATA_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SETUP_CUSTOM_METADATA_H__

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	constexpr auto kFinalized = "finalized";
	constexpr auto kFolderId = "folderId";
	constexpr auto kInstrumentHeight = "instrumentHeight";
	constexpr auto kIsFixed = "isFixed";
	constexpr auto kKnownPoint = "knownPoint";
	constexpr auto kRemoteId = "remoteId";
	constexpr auto kOwner = "owner";
	// sensor data
	constexpr auto kSensorData = "sensorData";
	namespace SensorData
	{
		constexpr auto kCompassAngle = "compassAngle";
		constexpr auto kCompassAccuracy = "compassAccuracy";
		constexpr auto kGnssAltitude = "gnssAltitude";
		constexpr auto kGnssHDOP = "gnssHDOP";
		constexpr auto kGnssGGAMessage = "gnssGGAMessage";
		constexpr auto kGnssLatitude = "gnssLatitude";
		constexpr auto kGnssLongitude = "gnssLongitude";
	}

	// sensor info
	constexpr auto kSensorInfo = "sensorInfo";
	namespace SensorInfo
	{
		constexpr auto kScannerType = "scannerType";
		constexpr auto kSerialNumber = "serialNumber";
		constexpr auto kHardwareVersion = "hardwareVersion";
		constexpr auto kFirmwareVersion = "firmwareVersion";
		constexpr auto kPublishingApplication = "publishingApplication";
		constexpr auto kPublishingApplicationVersion = "publishingApplicationVersion";
	}

	constexpr auto kVisData = "visData";
	namespace VisData
	{
		constexpr auto kDeltaPose = "deltaPose";
		constexpr auto kSourceSetup = "sourceSetup";
	}

	// targets
	constexpr auto kTargets = "targets";
	namespace Target
	{
		constexpr auto kName = "name";
		constexpr auto kReferencingObjectId = "referencingObjectId";
		constexpr auto kPosition = "position";
		constexpr auto kHeight = "height";
		constexpr auto kWeight = "weight";
		constexpr auto kType = "type";
		constexpr auto kControlPointId = "controlPointId";
		constexpr auto kTraversing = "traversing";
		constexpr auto kIsFit = "isFit";
		constexpr auto kRole = "role";
	}
}
/*
{
	"remoteId" : UUID,
	"folderId": UUID,
	"SensorInfo": {
		"scannerType" : string,
		"serialNumber": string,
		"hardwareVersion" : string,
		"firmwareVersion" : string,
		"publishingApplication": string,
 		"publishingApplicationVersion": string
	},
	"sensorData": {
			"gnssLatitude" : double,
			"gnssLongitude" : double,
			"gnssAltitude" : double,
			"gnssHDOP" : double,
			"gnssGGAMessage" : string,
			"compassAngle" : float,
			"compassAccuracy": int,
	},
	"visData": {
		"deltaPose": Matrix4d,
		"sourceSetup": UUID
	},
	"isFixed": bool,
	"instrumentHeight": float,
	"knownPoint": UUID,
	"finalized": bool
}
*/

#endif //  __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SETUP_CUSTOM_METADATA_H__

