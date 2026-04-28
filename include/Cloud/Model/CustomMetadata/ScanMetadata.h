//------------------------------------------------------------
// Name: ScanMetadata.h
//
// Description: Header for ScanMetadata class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SCAN_CUSTOM_METADATA_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SCAN_CUSTOM_METADATA_H__

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	constexpr auto kPointClouds = "pointClouds";
	constexpr auto kFiles = "files";
	constexpr auto kAssetId = "assetId";
	constexpr auto kRemoteId = "remoteId";
	constexpr auto kOwner = "owner";
	constexpr auto kFilename = "filename";
	constexpr auto kChecksum = "checksum";
	constexpr auto kFinalized = "finalized";
	constexpr auto kPanorama = "panorama";
	constexpr auto kSize = "size";
	constexpr auto kScanType = "scanType";
	constexpr auto kType = "type";
	constexpr auto kPlanarResolution = "planarResolution";
	constexpr auto kHorizontal = "horizontal";
	constexpr auto kVertical = "vertical";

	constexpr auto kScannerSettings = "scannerSettings";
	namespace ScannerSettings
	{
		constexpr auto kScanDensity = "scanDensity";
		constexpr auto kPanoramaMode = "panoramaMode";
		constexpr auto kExposure = "exposure";
		constexpr auto kIrEmissivity = "irEmissivity";
		constexpr auto kIrGain = "irGain";
	}

	// Raw Images
	constexpr auto kRawImages = "rawImages";
	constexpr auto kIntrinsicsParameters = "intrinsicsParameters";
	constexpr auto kExtrinsicsParameters = "extrinsicsParameters";
	constexpr auto kWidth = "width";
	constexpr auto kHeight = "height";
	constexpr auto kRangeMin = "rangeMin";
	constexpr auto kExposure = "exposure";
	constexpr auto kAzimuth = "azimuth";
}

/*
{
	"scanType": int,
	"scannerSettings": {
		"scanDensity": string,
		"panoramaMode": string,
		"exposure": int,
		"irEmissivity": float,
		"irGain": string
	},
	"pointClouds": [
		{
			"type" : int,
			"planarResolution": {
				"horizontal": int,
 				"vertical": int
			},
			"finalized" : bool,
			"files" : [
				{
					"assetId" : UUID,
					"filename" : string,
					"checksum" : string,
					"size" : int
				}
			]
		}
	],
	"panorama": {
 		"type" : int,
		"files" : [
			{
				"filename" : string,
				"checksum" : string,
				"size" : int,
				"finalized" : bool
			}
		]
	},
	"rawImages": [
 		{
 			"intrinsicsParameters": Matrix4f,
			"extrinsicsParameters": Matrix4f,
			"width": int,
 			"height": int,
 			"rangeMin": float,
			"exposure": int,
 			"azimuth": float,
			"files": [
				{
					"filename": string,
					"checksum": string,
					"size": int,
					"finalized": bool
				}
			]
		}
	],
	"finalized": bool,
}
*/

#endif //  __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SCAN_CUSTOM_METADATA_H__

