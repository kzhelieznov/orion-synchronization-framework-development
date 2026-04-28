//------------------------------------------------------------
// Name: CloudObjectSerializationConstants.h
//
// Description: Constants for CloudObject JSON serialization/deserialization
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_OBJECT_SERIALIZATION_CONSTANTS_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_OBJECT_SERIALIZATION_CONSTANTS_H__

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	// Common CloudObject JSON keys
	constexpr auto kId = "id";
	constexpr auto kLocalId = "localId";
	constexpr auto kType = "type";
	constexpr auto kName = "name";
	constexpr auto kDescription = "description";
	constexpr auto kCascadeModificationTime = "cascadeModificationTime";
	constexpr auto kModificationTime = "modificationTime";
	constexpr auto kOwner = "owner";
	constexpr auto kOriginalId = "originalId";
	constexpr auto kIsVisible = "isVisible";
	constexpr auto kIsLocked = "isLocked";
	constexpr auto kIsStarred = "isStarred";
	constexpr auto kIsDirty = "isDirty";
	constexpr auto kIsDeleted = "isDeleted";
	constexpr auto kHasConflict = "hasConflict";
	constexpr auto kHasLocalModifications = "hasLocalModifications";
	constexpr auto kIsUploaded = "isUploaded";
	constexpr auto kUploadProgress = "uploadProgress";
	constexpr auto kIsDownloaded = "isDownloaded";
	constexpr auto kDownloadProgress = "downloadProgress";
	constexpr auto kRemoteIds = "remoteIds";
	constexpr auto kRemoteId = "remoteId";
	constexpr auto kCustomMetadataVersion = "customMetadataVersion";
	constexpr auto kCustomMetadataId = "customMetadataId";

	// Common JSON keys
	constexpr auto kUuid = "uuid";
	constexpr auto kUri = "uri";
	constexpr auto kSize = "size";

	// CloudJob specific JSON keys
	constexpr auto kJobId = "jobId";
	constexpr auto kProjectId = "projectId";
	constexpr auto kSceneRootId = "sceneRootId";
	constexpr auto kProjectRootFolderId = "projectRootFolderId";
	constexpr auto kRemoteJobs = "remoteJobs";
	constexpr auto kSetupIds = "setupIds";
	constexpr auto kBundleIds = "bundleIds";
	constexpr auto kTagIds = "tagIds";
	constexpr auto kTagCategoryIds = "tagCategoryIds";
	constexpr auto kTagFieldLabelIds = "tagFieldLabelIds";
	constexpr auto kOrigin = "origin";
	constexpr auto kScannerSerialNumber = "scannerSerialNumber";
	constexpr auto kFolderId = "folderId";
	constexpr auto kThumbnail = "thumbnail";
	constexpr auto kThumbnailId = "thumbnailId";
	constexpr auto kThumbnailName = "thumbnailName";
	constexpr auto kLastModificationTime = "lastModificationTime";
	constexpr auto kLocationAddress = "locationAddress";
	constexpr auto kLocationGeopoint = "locationGeopoint";
	constexpr auto kHasGeoreferencingData = "hasGeoreferencingData";
	constexpr auto kX = "x";
	constexpr auto kY = "y";
	constexpr auto kZ = "z";
	constexpr auto kControlPoints = "controlPoints";
	constexpr auto kControlPointDeferredRemove = "controlPointDeferredRemove";

	// CloudSetup specific JSON keys
	constexpr auto kSetupId = "setupId";
	constexpr auto kBundleId = "bundleId";
	constexpr auto kAssetFolderId = "assetFolderId";
	constexpr auto kScanIds = "scanIds";
	constexpr auto kPosition = "position";
	constexpr auto kRotation = "rotation";
	constexpr auto kScale = "scale";
	constexpr auto kSensorModel = "sensorModel";
	constexpr auto kSensorType = "sensorType";
	constexpr auto kSensorSerialNumber = "sensorSerialNumber";
	constexpr auto kSensorFirmwareVersion = "sensorFirmwareVersion";
	constexpr auto kHasThumbnail = "hasThumbnail";
	constexpr auto kThumbnailWidth = "thumbnailWidth";
	constexpr auto kThumbnailHeight = "thumbnailHeight";
	constexpr auto kThumbnailFileSize = "thumbnailFileSize";
	constexpr auto kThumbnailChecksum = "thumbnailChecksum";
	constexpr auto kSensorInfo = "sensorInfo";
	constexpr auto kVisData = "visData";
	constexpr auto kSensorData = "sensorData";
	constexpr auto kKnownPoint = "knownPoint";
	constexpr auto kIsFixed = "isFixed";
	constexpr auto kInstrumentHeight = "instrumentHeight";
	constexpr auto kThumbnailProperties = "thumbnailProperties";
	constexpr auto kTargets = "targets";

	// TargetData JSON keys
	constexpr auto kTargetName = "name";
	constexpr auto kReferencingObjectId = "referencingObjectId";
	constexpr auto kTargetPosition = "position";
	constexpr auto kTargetHeight = "height";
	constexpr auto kTargetWeight = "weight";
	constexpr auto kTargetType = "type";
	constexpr auto kControlPointId = "controlPointId";
	constexpr auto kTraversing = "traversing";
	constexpr auto kIsFit = "isFit";
	constexpr auto kTargetRole = "role";

	// ControlPointData JSON keys
	constexpr auto kControlPointName = "name";
	constexpr auto kControlPointPosition = "position";

	constexpr auto kScannerType = "scannerType";
	constexpr auto kSerialNumber = "serialNumber";
	constexpr auto kHardwareVersion = "hardwareVersion";
	constexpr auto kFirmwareVersion = "firmwareVersion";
	constexpr auto kPublishingApplication = "publishingApplication";
	constexpr auto kPublishingApplicationVersion = "publishingApplicationVersion";
	constexpr auto kDeltaPose = "deltaPose";
	constexpr auto kSourceSetup = "sourceSetup";
	constexpr auto kCompassData = "compassData";
	constexpr auto kAngle = "angle";
	constexpr auto kAccuracy = "accuracy";
	constexpr auto kGnssData = "gnssData";
	constexpr auto kLatitude = "latitude";
	constexpr auto kLongitude = "longitude";
	constexpr auto kAltitude = "altitude";
	constexpr auto kHdop = "hdop";
	constexpr auto kGGAMessage = "gGAMessage";

	// CloudScan specific JSON keys
	constexpr auto kScanId = "scanId";
	constexpr auto kBundles = "bundles";
	constexpr auto kScanPositionMatrix = "scanPositionMatrix";
	constexpr auto kRows = "rows";
	constexpr auto kCols = "cols";
	constexpr auto kData = "data";
	constexpr auto kFiles = "files";
	constexpr auto kScanDataAssetId = "scanDataAssetId";
	constexpr auto kRawImages = "rawImages";
	constexpr auto kScanType = "scanType";
	constexpr auto kScannerSettings = "scannerSettings";
	constexpr auto kScanDensity = "scanDensity";
	constexpr auto kPanoramaMode = "panoramaMode";
	constexpr auto kExposure = "exposure";
	constexpr auto kAzimuth = "azimuth";
	constexpr auto kIntrinsicsParameters = "intrinsicsParameters";
	constexpr auto kExtrinsicsParameters = "extrinsicsParameters";
	constexpr auto kWidth = "width";
	constexpr auto kHeight = "height";
	constexpr auto kRangeMin = "rangeMin";
	constexpr auto kIrEmissivity = "irEmissivity";
	constexpr auto kIrGain = "irGain";
	constexpr auto kContainerType = "containerType";
	constexpr auto kPlanarResolution = "planarResolution";
	constexpr auto kHorizontal = "horizontal";
	constexpr auto kVertical = "vertical";
	constexpr auto kIsFinalized = "isFinalized";
	constexpr auto kIsSynchronized = "isSynchronized";
	constexpr auto kPanorama = "panorama";
	constexpr auto kRawImagesCount = "rawImagesCount";
	constexpr auto kPointClouds = "pointClouds";
	constexpr auto kAssetId = "assetId";
	constexpr auto kFileName = "fileName";
	constexpr auto kFileSize = "fileSize";
	constexpr auto kChecksum = "checksum";

	// CloudBundle specific JSON keys
	constexpr auto kLinks = "links";
	constexpr auto kSetupFrom = "setupFrom";
	constexpr auto kSetupTo = "setupTo";
	constexpr auto kLinkType = "linkType";
	constexpr auto kQuality = "quality";
	constexpr auto kOffset = "offset";
	constexpr auto kLocked = "locked";
	constexpr auto kRequiresAdjustment = "requiresAdjustment";

	// CloudTag specific JSON keys
	constexpr auto kAttachments = "attachments";
	constexpr auto kAttachmentType = "attachmentType";
	constexpr auto kFileReference = "fileReference";
	constexpr auto kFields = "fields";

	constexpr auto kCameraPosition = "cameraPosition";
	constexpr auto kCategories = "categories";
	constexpr auto kOwnerId = "ownerId";
	constexpr auto kParentId = "parentId";

	constexpr auto kCategoryId = "categoryId";
	constexpr auto kFieldLabelId = "fieldLabelId";
	constexpr auto kValueId = "valueId";

	constexpr auto kDownloadUrl = "downloadUrl";

	// CloudTagAttachment specific JSON keys
	constexpr auto kMimeType = "mimeType";
	constexpr auto kUploadUrl = "uploadUrl";

	// FileReference specific JSON keys
	constexpr auto kReferencedAsset = "referencedAsset";
	constexpr auto kLocalFileReference = "localFileReference";

	// CloudTagFieldLabel / CloudTagCategory specific JSON keys
	constexpr auto kPriority = "priority";
	constexpr auto kValues = "values";
	constexpr auto kValue = "value";
	constexpr auto kColor = "color";
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_OBJECT_SERIALIZATION_CONSTANTS_H__
