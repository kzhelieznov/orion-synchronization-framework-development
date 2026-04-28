//------------------------------------------------------------
// Name: ThumbnailMetadata.h
//
// Description: Header for JobMetadata class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_THUMBNAIL_METADATA_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_THUMBNAIL_METADATA_H__

/*
Metadata structure:

{
	"thumbnail": {
	    "id" : UUID,
	    "name" : string,
	    "lastModificationTime" : uint,
	}
}
*/

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	namespace Thumbnail
	{
		constexpr auto kThumbnail = "thumbnail";
		constexpr auto kThumbnailId = "id";
		constexpr auto kThumbnailName = "name";
		constexpr auto kLastModificationTime = "lastModificationTime";
	}
}

#endif //  __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_THUMBNAIL_METADATA_H__
