//------------------------------------------------------------
// Name: TagMetadata.h
//
// Description: Header for TagMetadata constants
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_TAG_METADATA_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_TAG_METADATA_H__

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	constexpr auto kAttachments = "attachments";
	constexpr auto kAttachmentType = "attachmentType";

	namespace Attachment
	{
		constexpr auto kUuid = "uuid";
		constexpr auto kOriginalId = "originalId";
		constexpr auto kMIMEType = "mimeType";
		constexpr auto kUri = "uri";
		constexpr auto kUploadUrl = "uploadUrl";
	}

	namespace FileRef
	{
		constexpr auto kFileReference = "fileReference";
		constexpr auto kSize = "size";
		constexpr auto kUri = "uri";
		constexpr auto kReferencedAsset = "referencedAsset";
		constexpr auto kLocalFileReference = "localFileReference";
		constexpr auto kChecksum = "checksum";
		constexpr auto kVisible = "visible";
	}

	namespace AttachmentThumbnail
	{
		constexpr auto kThumbnailProperties = "thumbnailProperties";
	}
}

#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_TAG_METADATA_H__
