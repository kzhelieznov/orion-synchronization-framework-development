//------------------------------------------------------------
// Name: JobMetadata.h
//
// Description: Header for JobMetadata class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_JOB_CUSTOM_METADATA_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_JOB_CUSTOM_METADATA_H__

#include "Common/CommonMetadata.h"

/*
Metadata structure:

{
	"contributors": [
		{
			"type": int,
			"remoteId": UUID,
			"name" : string,
			"description" : string,
			"scannerSerialNumber": string,
			"folderId": UUID,
			"thumbnailId": UUID,
			"locationAddress": string,
			"locationGeopoint": {
				"x": double,
				"y": double,
			},
			"hasGeoreferencingData": bool
		}
	],
	"origin" : {
		"x" : double,
		"y" : double,
		"z" : double
	},

	"finalized" : bool
}
*/

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	constexpr auto kContributors = "contributors";
	constexpr auto kDescription = "description";
	constexpr auto kFinalized = "finalized";
	constexpr auto kFolderId = "folderId";
	constexpr auto kHasGeoreferencingData = "hasGeoreferencingData";
	constexpr auto kLocationAddress = "locationAddress";
	constexpr auto kLocationGeopoint = "locationGeopoint";
	constexpr auto kName = "name";
	constexpr auto kOrigin = "origin";
	constexpr auto kRemoteId = "remoteId";
	constexpr auto kScannerSerialNumber = "scannerSerialNumber";
	constexpr auto kType = "type";

	// ControlPoint data constants
	constexpr auto kControlPoints = "controlPoints";
	namespace ControlPoint
	{
		constexpr auto kId = "id";
		constexpr auto kName = "name";
		constexpr auto kPosition = "position";
	}
}

#endif //  __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_JOB_CUSTOM_METADATA_H__
