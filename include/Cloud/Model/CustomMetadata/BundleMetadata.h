//------------------------------------------------------------
// Name: BundleMetadata.h
//
// Description: Header for BundleMetadata class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_BUNDLE_CUSTOM_METADATA_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_BUNDLE_CUSTOM_METADATA_H__

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{

	constexpr auto kDescription = "description";
	constexpr auto kLinks = "links";
	constexpr auto kRemoteId = "remoteId";
	constexpr auto kOwner = "owner";
	constexpr auto kRequiresAdjustment = "requiresAdjustment";
	namespace Link
	{
		constexpr auto kSetupFrom = "setupFrom";
		constexpr auto kSetupTo = "setupTo";
		constexpr auto kLinkType = "linkType";
		constexpr auto kQuality = "quality";
		constexpr auto kOffset = "offset";
		constexpr auto kLocked = "locked";
	}

}
/*
{
	"remoteId" : UUID,
	"description" : string,
	"requiresAdjustment" : bool,
	"links" : [
		{
			"setupFrom" : UUID,
			"setupTo" : UUID,
			"linkType" : int,
			"quality" : double,
			"offset" : Matrix4d,
			"locked" : bool
		}
	]
}
*/

#endif //  __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_BUNDLE_CUSTOM_METADATA_H__

