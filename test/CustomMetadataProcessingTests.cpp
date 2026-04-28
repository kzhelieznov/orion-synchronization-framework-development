//------------------------------------------------------------
// Name: CustomMetadataProcessingTests.cpp
//
// Description: Tests for Custom Metadata serialization and
//              deserialization.
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Uuid.h"
#include <Helpers/Json.h>

#include <Cloud/Model/CloudJob.h>
#include <Cloud/Model/CloudScan.h>
#include <Cloud/Model/CloudSetup.h>
#include <Cloud/Model/CloudTag.h>
#include <Cloud/Model/TargetData.h>
#include <Cloud/Model/ControlPointData.h>
#include <Cloud/Model/CustomMetadata/JobMetadataDeserializer.h>
#include <Cloud/Model/CustomMetadata/JobMetadataSerializer.h>
#include <Cloud/Model/CustomMetadata/SetupMetadataDeserializer.h>
#include <Cloud/Model/CustomMetadata/SetupMetadataSerializer.h>
#include <Cloud/Model/CustomMetadata/ScanMetadataDeserializer.h>
#include <Cloud/Model/CustomMetadata/ScanMetadataSerializer.h>
#include <Cloud/Model/CustomMetadata/TagMetadataDeserializer.h>
#include <Cloud/Model/CustomMetadata/TagMetadataSerializer.h>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <string>

using namespace Hexagon::Orion;

namespace
{
	Cloud::Model::JobProperties CreateProperties(int n = 0)
	{
		Cloud::Model::JobProperties properties;
		properties.m_name = "Field Test Job " + std::to_string(n);
		properties.m_description = "Field test job for test purposes " + std::to_string(n);
		properties.m_scannerSerialNumber = "BLK360G2-" + std::to_string(123456 + n);
		properties.m_folderId = Base::Uuid::Random();
		properties.m_thumbnail = { Base::Uuid::Random(), "thumbnail.jpeg", 12345 };
		properties.m_locationAddress = "Unit tests repository for job " + std::to_string(n);
		properties.m_locationGeopoint = Helpers::Math::Vector2d(2, 4);
		properties.m_hasGeoreferencingData = (n % 2 == 0);
		return properties;
	}

	Cloud::Model::CloudJob::Ptr CreateJob()
	{
		using namespace Cloud::Model;

		const auto remoteJobId = Base::Uuid::Random();
		const Helpers::Math::Vector3d origin(1.0, 2.0, 4.0);
		const auto properties = CreateProperties(0);

		CloudJob::Ptr job = std::make_shared<CloudJob>();
		job->AssignRemoteJob(remoteJobId, properties.m_scannerSerialNumber);
		job->SetName(remoteJobId, properties.m_name);
		job->SetDescription(remoteJobId, properties.m_description);
		job->SetAssetsFolder(remoteJobId, properties.m_folderId);
		job->SetThumbnail(remoteJobId, properties.m_thumbnail);
		job->SetLocationAddress(remoteJobId, properties.m_locationAddress);
		job->SetLocationGeopoint(remoteJobId, properties.m_locationGeopoint);
		job->SetHasGeoreferencingData(remoteJobId, properties.m_hasGeoreferencingData);
		job->SetOrigin(origin);
		//job->SetAsset(remoteJobId, properties.m_folderId);

		std::vector<ControlPointData> controlPoints;
		controlPoints.push_back(ControlPointData{
			.m_id = Base::Uuid::Random(),
			.m_position = Helpers::Math::Vector3d{ 10.0, 20.0, 30.0 },
			.m_name = "Control Point 1"
		});
		controlPoints.push_back(ControlPointData{
			.m_id = Base::Uuid::Random(),
			.m_position = Helpers::Math::Vector3d{ 40.0, 50.0, 60.0 },
			.m_name = "Control Point 2"
		});

		job->SetControlPoints(std::move(controlPoints));

		return job;
	}

	Cloud::Model::CloudSetup::Ptr CreateSetup()
	{
		using namespace Cloud::Model;

		const auto remoteJobId = Base::Uuid::Random();
		const auto remoteSetupId = Base::Uuid::Random();
		const auto folderId = Base::Uuid::Random();
		const bool isFixed = true;
		const float instrumentHeight = 2.0f;
		const auto knownPointId = Base::Uuid::Random();

		const CloudSetup::SensorInfo sensorInfo {
			.m_scannerType = "BLK360G2",
			.m_serialNumber = "BLK360G2-123456",
			.m_hardwareVersion = "1.0",
			.m_firmwareVersion = "2.0",
			.m_publishingApplication = "CycloneField360",
			.m_publishingApplicationVersion = "5.1.0"
		};
		const CloudSetup::SensorData sensorData {
			.m_gnssData {
				.m_latitude = 32.0,
				.m_longitude = 8.0,
				.m_altitude = 1.0,
				.m_hdop = 2.0,
				.m_gGAMessage = "GGA message example"
			},
				.m_compassData {
					.m_angle = 1.0f,
					.m_accuracy = 1
				}
		};
		const CloudSetup::VisData visData {
			.m_deltaPose = Helpers::Math::Matrix4d {
				1.0, 2.0, 4.0, 8.0,
				16.0, 32.0, 64.0, 128.0,
				256.0, 512.0, 1024.0, 2048.0,
				4096.0, 8192.0, 16384.0, 32768.0
			},
				.m_sourceSetup = Base::Uuid::Random()
		};
		std::unordered_map<Base::Uuid, TargetData> targets
		{
			{
				Base::Uuid::Random(),
				TargetData {
					.m_name = "Target 0",
					.m_position = Base::Vertex{
						Helpers::Math::Vector3d{ 1.0, 2.0, 3.0 },
						20
					},
					.m_referencingObjectId = Base::Uuid::Random(),
					.m_height = 2.0,
					.m_weight = 3.0,
					.m_type = TargetData::TargetType::Natural,
					.m_controlPointId = Base::Uuid::Random(),
					.m_traversing = TargetData::TraversingType::Backsight,
					.m_isFit = true,
					.m_role = TargetData::TargetRole::CheckPoint,
				},
			},
			{
				Base::Uuid::Random(),
				TargetData {
					.m_name = "Target 1",
					.m_position = Base::Vertex{
						Helpers::Math::Vector3d{ 4.0, 5.0, 6.0 },
						90
					},
					.m_referencingObjectId = Base::Uuid::Random(),
					.m_height = 2.0,
					.m_weight = 3.0,
					.m_type = TargetData::TargetType::OverKnownPoint,
					.m_controlPointId = Base::Uuid::Random(),
					.m_traversing = TargetData::TraversingType::Foresight,
					.m_isFit = true,
					.m_role = TargetData::TargetRole::ControlPoint,
				},
			},
		};

		constexpr auto serialNumber = "BLK360G2-123456";
		const auto ownerIdentifier = CloudJob::CreateOwnerIdentifier(serialNumber, remoteJobId);
		CloudSetup::Ptr setup = std::make_shared<CloudSetup>();
		setup->SetOwner(ownerIdentifier);
		setup->SetRemoteId(ownerIdentifier, remoteSetupId);
		setup->SetName("Test Setup 001");
		setup->SetAssetFolderId(folderId);
		setup->SetFixed(isFixed);
		setup->SetInstrumentHeight(instrumentHeight);
		setup->SetKnownPoint(knownPointId);
		setup->SetSensorInfo(sensorInfo);
		setup->SetSensorData(sensorData);
		setup->SetVisData(visData);
		setup->SetTargets(std::move(targets));

		return setup;
	}

	Cloud::Model::CloudScan::Ptr CreateScan(const Base::Uuid &remoteSetupId = Base::Uuid::Random())
	{
		using namespace Cloud::Model;

		const Base::Uuid scanDataAssetId = Base::Uuid::Random();
		const CloudScan::ScanType scanType = CloudScan::ScanType::FullDome;

		const CloudScan::ScannerSettings scannerSettings {
			.m_scanDensity = "High",
			.m_panoramaMode = "HDR",
			.m_exposure = 10,
			.m_irEmissivity = 0.125f,
			.m_irGain = "Normal"
		};

		const CloudScan::PointCloud lwpoPointCloud {
			.m_containerType = CloudScan::PointCloudContainerType::LWPO,
			.m_planarResolution = { .m_horizontal = 800, .m_vertical = 600 },
			.m_files = {
				{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "intensity", .m_checksum = "c3c1ff1560c5514e45a2395aba504be7" },
				{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "range", .m_checksum = "a1b2c3d4e5f60708090a0b0c0d0e0f10" },
				{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "validity", .m_checksum = "d1d4175aa43599a05e54155f2d4beff1" },
				{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = remoteSetupId.ToString() + ".def", .m_checksum = "c0ffee1234567890abcdef1234567890" }
			},
				.m_isFinalized = true,
				.m_isSynchronized = true
		};

		const CloudScan::PointCloud hspcPointCloud {
			.m_containerType = CloudScan::PointCloudContainerType::HSPC,
			.m_planarResolution = { .m_horizontal = 800, .m_vertical = 600 },
			.m_files = {
				{ .m_size = 256 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = remoteSetupId.ToString() + ".hspc", .m_checksum = "b1e7d9ec761a87d1ac274e61fbe2f7fe" },
			},
				.m_isFinalized = true,
				.m_isSynchronized = true
		};

		const CloudScan::PointCloud e57PointCloud {
			.m_containerType = CloudScan::PointCloudContainerType::E57,
			.m_planarResolution = { .m_horizontal = 800, .m_vertical = 600 },
			.m_files = {
				{ .m_size = 1024 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = remoteSetupId.ToString() + ".e57", .m_checksum = "ca4d814e3b85469ce789b49a6aec3bf7" },
			},
				.m_isFinalized = false,
				.m_isSynchronized = false
		};

		const CloudScan::PointCloud rawPointCloud {
			.m_containerType = CloudScan::PointCloudContainerType::RAW,
			.m_planarResolution = { .m_horizontal = 800, .m_vertical = 600 },
			.m_files = {
				{ .m_size = 2048 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = remoteSetupId.ToString() + ".raw", .m_checksum = "bfe9c7c368c14bff7234649e8a575c66" },
			},
				.m_isFinalized = true,
				.m_isSynchronized = false
		};

		const CloudScan::Panorama panorama {
			.m_type = CloudScan::PanoramaType::HDR,
			.m_files = {
				{ .m_size = 512 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "front", .m_checksum = "5c8f894d23af99965a0c2f6b64f19f20" },
				{ .m_size = 512 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "back", .m_checksum = "644b3efb113fbd7c7f3ee50aa0519095" },
				{ .m_size = 512 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "left", .m_checksum = "e276451cd06e1b2040b2ecbd11c52ef6" },
				{ .m_size = 512 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "right", .m_checksum = "9e0dc6094001a4665893dfa1490788ca" },
				{ .m_size = 512 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "top", .m_checksum = "e3666b66897eba34f68db0a8ef704fff" },
				{ .m_size = 512 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "bottom", .m_checksum = "b83a99a1f186162bfca0e1564b1cbec0" }
			}
		};

		const CloudScan::RawImage rawImage {
			.m_intrinsicsParameters = Helpers::Math::Matrix4f {
				{ 1.0f, 2.0f, 4.0f, 8.0f },
				{ 16.0f, 32.0f, 48.0f, 64.0f },
				{ 128.0f, 256.0f, 512.0f, 1024.0f },
				{ 2048.0f, 4096.0f, 8192.0f, 16384.0f }
			},
				.m_extrinsicsParameters = Helpers::Math::Matrix4f {
					{ 8.0f, 4.0f, 2.0f, 1.0f },
					{ 64.0f, 32.0f, 16.0f, 8.0f },
					{ 1024.0f, 512.0f, 256.0f, 128.0f },
					{ 16384.0f, 8192.0f, 4096.0f, 2048.0f }
				},
				.m_width = 1920,
				.m_height = 1080,
				.m_rangeMin = 0.5f,
				.m_exposure = 10,
				.m_azimuth = 0.0f,
				.m_files = {
					{ .m_size = 256 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "image.raw", .m_checksum = "f1e2d3c4b5a697887766554433221100" }
				}
		};

		CloudScan::Ptr scan = std::make_shared<CloudScan>();
		scan->SetParentSetupId(remoteSetupId);
		scan->SetScanDataAssetId(scanDataAssetId);
		scan->SetScanType(scanType);
		scan->SetScannerSettings(scannerSettings);
		scan->AddOrUpdatePointCloud(lwpoPointCloud);
		scan->AddOrUpdatePointCloud(hspcPointCloud);
		scan->AddOrUpdatePointCloud(e57PointCloud);
		scan->AddOrUpdatePointCloud(rawPointCloud);
		scan->SetPanorama(panorama);
		scan->AddRawImage(rawImage);

		return scan;
	}

	Cloud::Model::TagAttachment CreateAttachment(int n = 0)
	{
		Cloud::Model::TagAttachment attachment;
		attachment.m_uuid = Base::Uuid::Random();
		attachment.m_originalId = Base::Uuid::Random();
		attachment.m_MIMEType = "image/jpeg";
		attachment.m_fileReference = {
			.m_size = 128 * 1024,
			.m_referencedAsset = Base::Uuid::Random(),
			.m_uri = "",
			.m_localFileReference = "attachment_" + std::to_string(n) + ".jpg",
			.m_checksum = "abc123checksum" + std::to_string(n),
			.m_visible = true
		};
		attachment.m_thumbnail = {
			Base::Uuid::Random(),
			"thumb_" + std::to_string(n) + ".jpg",
			static_cast<uint64_t>(100000 + n)
		};
		return attachment;
	}

	Cloud::Model::CloudTag::Ptr CreateTag(int attachmentCount = 1, bool withThumbnail = true)
	{
		using namespace Cloud::Model;

		CloudTag::Ptr tag = std::make_shared<CloudTag>();
		tag->SetName("Test Tag");

		if (withThumbnail)
		{
			CloudTag::TagThumbnail thumbnail;
			thumbnail.m_id = Base::Uuid::Random();
			thumbnail.m_name = "tag_thumbnail.jpg";
			thumbnail.m_lastModificationTime = 1234567890;
			tag->SetThumbnail(thumbnail);
		}

		for (int i = 0; i < attachmentCount; ++i)
		{
			tag->AddAttachment(CreateAttachment(i));
		}

		return tag;
	}

	void CompareJobCustomMetadata(const Cloud::Model::CloudJob &lhs, const Cloud::Model::CloudJob &rhs)
	{
		ASSERT_EQ(lhs.GetRemoteJobIds().size(), rhs.GetRemoteJobIds().size());
		for (const auto &remoteJobId : lhs.GetRemoteJobIds())
		{
			const auto &lhsProperties = lhs.GetRemoteJobProperties(remoteJobId);
			const auto &rhsProperties = rhs.GetRemoteJobProperties(remoteJobId);
			EXPECT_EQ(lhsProperties.m_name, rhsProperties.m_name);
			EXPECT_EQ(lhsProperties.m_description, rhsProperties.m_description);
			EXPECT_EQ(lhsProperties.m_scannerSerialNumber, rhsProperties.m_scannerSerialNumber);
			EXPECT_EQ(lhsProperties.m_folderId, rhsProperties.m_folderId);
			EXPECT_EQ(lhsProperties.m_thumbnail.m_id, rhsProperties.m_thumbnail.m_id);
			EXPECT_EQ(lhsProperties.m_thumbnail.m_name, rhsProperties.m_thumbnail.m_name);
			EXPECT_EQ(lhsProperties.m_thumbnail.m_lastModificationTime, rhsProperties.m_thumbnail.m_lastModificationTime);
			EXPECT_EQ(lhsProperties.m_locationAddress, rhsProperties.m_locationAddress);
			EXPECT_EQ(lhsProperties.m_locationGeopoint, rhsProperties.m_locationGeopoint);
			EXPECT_EQ(lhsProperties.m_hasGeoreferencingData, rhsProperties.m_hasGeoreferencingData);
		}
		EXPECT_EQ(lhs.GetOrigin(), rhs.GetOrigin());
		EXPECT_EQ(lhs.GetControlPoints(), rhs.GetControlPoints());
	}

	void CompareSetupCustomMetadata(const Cloud::Model::CloudSetup &lhs, const Cloud::Model::CloudSetup &rhs)
	{
		ASSERT_FALSE(lhs.GetOwner().empty());
		ASSERT_FALSE(rhs.GetOwner().empty());
		EXPECT_EQ(lhs.GetOwnedRemoteId(), rhs.GetOwnedRemoteId());
		EXPECT_EQ(lhs.GetAssetFolderId(), rhs.GetAssetFolderId());
		EXPECT_EQ(lhs.IsFixed(), rhs.IsFixed());
		EXPECT_EQ(lhs.GetInstrumentHeight(), rhs.GetInstrumentHeight());
		EXPECT_EQ(lhs.GetKnownPoint(), rhs.GetKnownPoint());
		EXPECT_EQ(lhs.GetSensorInfo().m_scannerType, rhs.GetSensorInfo().m_scannerType);
		EXPECT_EQ(lhs.GetSensorInfo().m_serialNumber, rhs.GetSensorInfo().m_serialNumber);
		EXPECT_EQ(lhs.GetSensorInfo().m_hardwareVersion, rhs.GetSensorInfo().m_hardwareVersion);
		EXPECT_EQ(lhs.GetSensorInfo().m_firmwareVersion, rhs.GetSensorInfo().m_firmwareVersion);
		EXPECT_EQ(lhs.GetSensorInfo().m_publishingApplication, rhs.GetSensorInfo().m_publishingApplication);
		EXPECT_EQ(lhs.GetSensorInfo().m_publishingApplicationVersion, rhs.GetSensorInfo().m_publishingApplicationVersion);
		EXPECT_EQ(lhs.GetSensorData().m_gnssData.m_latitude, rhs.GetSensorData().m_gnssData.m_latitude);
		EXPECT_EQ(lhs.GetSensorData().m_gnssData.m_longitude, rhs.GetSensorData().m_gnssData.m_longitude);
		EXPECT_EQ(lhs.GetSensorData().m_gnssData.m_altitude, rhs.GetSensorData().m_gnssData.m_altitude);
		EXPECT_EQ(lhs.GetSensorData().m_gnssData.m_hdop, rhs.GetSensorData().m_gnssData.m_hdop);
		EXPECT_EQ(lhs.GetSensorData().m_gnssData.m_gGAMessage, rhs.GetSensorData().m_gnssData.m_gGAMessage);
		EXPECT_EQ(lhs.GetSensorData().m_compassData.m_angle, rhs.GetSensorData().m_compassData.m_angle);
		EXPECT_EQ(lhs.GetSensorData().m_compassData.m_accuracy, rhs.GetSensorData().m_compassData.m_accuracy);
		EXPECT_EQ(lhs.GetVisData().m_deltaPose, rhs.GetVisData().m_deltaPose);
		EXPECT_EQ(lhs.GetVisData().m_sourceSetup, rhs.GetVisData().m_sourceSetup);
		EXPECT_EQ(lhs.GetTargets(), rhs.GetTargets());
	}

	void ComparePointCloud(const Cloud::Model::CloudScan::PointCloud &lhs, const Cloud::Model::CloudScan::PointCloud &rhs)
	{
		EXPECT_EQ(lhs.m_containerType, rhs.m_containerType);
		EXPECT_EQ(lhs.m_planarResolution, rhs.m_planarResolution);
		EXPECT_EQ(lhs.m_files, rhs.m_files);
		EXPECT_EQ(lhs.m_isFinalized, rhs.m_isFinalized);
	}


	void CompareScanCustomMetadata(const Cloud::Model::CloudScan &lhs, const Cloud::Model::CloudScan &rhs)
	{
		//EXPECT_EQ(lhs.GetParentSetupId(), rhs.GetParentSetupId());
		//EXPECT_EQ(lhs.GetScanDataAssetId(), rhs.GetScanDataAssetId());
		EXPECT_EQ(lhs.GetScanType(), rhs.GetScanType());
		EXPECT_EQ(lhs.GetScannerSettings(), rhs.GetScannerSettings());
		EXPECT_EQ(lhs.GetPanorama(), rhs.GetPanorama());
		EXPECT_EQ(lhs.GetRawImages(), rhs.GetRawImages());
		ComparePointCloud(lhs.GetLwpo(), rhs.GetLwpo());
		ComparePointCloud(lhs.GetHspc(), rhs.GetHspc());
		ComparePointCloud(lhs.GetE57(), rhs.GetE57());
		ComparePointCloud(lhs.GetRaw(), rhs.GetRaw());
	}

	void CompareAttachment(const Cloud::Model::TagAttachment &lhs, const Cloud::Model::TagAttachment &rhs)
	{
		EXPECT_EQ(lhs.m_uuid, rhs.m_uuid);
		EXPECT_EQ(lhs.m_originalId, rhs.m_originalId);
		EXPECT_EQ(lhs.m_MIMEType, rhs.m_MIMEType);
		EXPECT_EQ(lhs.m_fileReference.m_size, rhs.m_fileReference.m_size);
		EXPECT_EQ(lhs.m_fileReference.m_referencedAsset, rhs.m_fileReference.m_referencedAsset);
		EXPECT_EQ(lhs.m_fileReference.m_localFileReference, rhs.m_fileReference.m_localFileReference);
		EXPECT_EQ(lhs.m_fileReference.m_checksum, rhs.m_fileReference.m_checksum);
		EXPECT_EQ(lhs.m_fileReference.m_visible, rhs.m_fileReference.m_visible);
		EXPECT_EQ(lhs.m_thumbnail.m_id, rhs.m_thumbnail.m_id);
		EXPECT_EQ(lhs.m_thumbnail.m_name, rhs.m_thumbnail.m_name);
		EXPECT_EQ(lhs.m_thumbnail.m_lastModificationTime, rhs.m_thumbnail.m_lastModificationTime);
	}

	void CompareTagCustomMetadata(const Cloud::Model::CloudTag &lhs, const Cloud::Model::CloudTag &rhs)
	{
		EXPECT_EQ(lhs.GetThumbnail().m_id, rhs.GetThumbnail().m_id);
		EXPECT_EQ(lhs.GetThumbnail().m_name, rhs.GetThumbnail().m_name);
		EXPECT_EQ(lhs.GetThumbnail().m_lastModificationTime, rhs.GetThumbnail().m_lastModificationTime);

		ASSERT_EQ(lhs.GetAttachments().size(), rhs.GetAttachments().size());
		for (size_t i = 0; i < lhs.GetAttachments().size(); ++i)
		{
			CompareAttachment(lhs.GetAttachments().at(i), rhs.GetAttachments().at(i));
		}
	}
}

TEST(CustomMetadataProcessingTests, CloudJobSerialization)
{
	using namespace Hexagon::Orion::Cloud::Model;

	CloudJob::Ptr job = CreateJob();

	auto serializer = CustomMetadata::JobMetadataSerializer::Create();
	const std::string serializedData = serializer->Serialize(*job);
	//std::cout << "Serialized data: " << serializedData << std::endl;
	auto deserializer = CustomMetadata::JobMetadataDeserializer::Create();
	CloudJob::Ptr jobWithDeserializedMetadata = std::make_shared<CloudJob>();
	const auto &jsonObject = nlohmann::json::parse(serializedData);
	ASSERT_NO_THROW(deserializer->Deserialize(*jobWithDeserializedMetadata, nlohmann::json::to_bson(jsonObject)));
	CompareJobCustomMetadata(*job, *jobWithDeserializedMetadata);
}


TEST(CustomMetadataProcessingTests, CloudSetupSerialization)
{
	using namespace Hexagon::Orion::Cloud::Model;

	CloudSetup::Ptr setup = CreateSetup();

	auto serializer = CustomMetadata::SetupMetadataSerializer::Create();
	const std::string serializedData = serializer->Serialize(*setup);
	//std::cout << "Serialized data: " << serializedData << std::endl;

	auto deserializer = CustomMetadata::SetupMetadataDeserializer::Create();
	CloudSetup::Ptr setupWithDeserializedMetadata = std::make_shared<CloudSetup>();

	const auto &jsonObject = nlohmann::json::parse(serializedData);
	ASSERT_NO_THROW(deserializer->Deserialize(*setupWithDeserializedMetadata, nlohmann::json::to_bson(jsonObject)));

	CompareSetupCustomMetadata(*setup, *setupWithDeserializedMetadata);
}

TEST(CustomMetadataProcessingTests, CloudScanSerialization)
{
	using namespace Hexagon::Orion::Cloud::Model;

	CloudScan::Ptr scan = CreateScan();

	auto serializer = CustomMetadata::ScanMetadataSerializer::Create();
	const std::string serializedData = serializer->Serialize(*scan);
	//std::cout << "Serialized data: " << serializedData << std::endl;

	auto deserializer = CustomMetadata::ScanMetadataDeserializer::Create();
	CloudScan::Ptr scanWithDeserializedMetadata = std::make_shared<CloudScan>();

	const auto &jsonObject = nlohmann::json::parse(serializedData);
	ASSERT_NO_THROW(deserializer->Deserialize(*scanWithDeserializedMetadata, nlohmann::json::to_bson(jsonObject)));

	CompareScanCustomMetadata(*scan, *scanWithDeserializedMetadata);
}

TEST(CustomMetadataProcessingTests, TargetDataCorruptionDeserialization)
{
	using namespace Hexagon::Orion::Cloud::Model;

	CloudSetup::Ptr setup = CreateSetup();

	auto serializer = CustomMetadata::SetupMetadataSerializer::Create();
	const std::string serializedData = serializer->Serialize(*setup);
	auto jsonSetup = nlohmann::json::from_bson(nlohmann::json::to_bson(nlohmann::json::parse(serializedData)));

	// Extract targets object from serialized data (it's a map with UUID keys)
	ASSERT_TRUE(jsonSetup.contains("targets"));
	auto targetsObject = jsonSetup["targets"];
	ASSERT_FALSE(targetsObject.empty());

	// Get first target UUID key and value
	auto firstTargetIter = targetsObject.items().begin();
	std::string firstTargetUuid = firstTargetIter.key();

	// Test: Missing "Target" object
	{
		auto jsonCorruptedSetup = jsonSetup;
		jsonCorruptedSetup.erase("targets");

		auto deserializer = CustomMetadata::SetupMetadataDeserializer::Create();
		CloudSetup::Ptr setupDes = std::make_shared<CloudSetup>();

		EXPECT_THROW(
			deserializer->Deserialize(*setupDes, nlohmann::json::to_bson(jsonCorruptedSetup)),
			std::exception
		);
	}

	// Test: Missing all objects inside "Target" object
	{
		auto jsonCorruptedSetup = jsonSetup;
		jsonCorruptedSetup["targets"] = {};

		auto deserializer = CustomMetadata::SetupMetadataDeserializer::Create();
		CloudSetup::Ptr setupDes = std::make_shared<CloudSetup>();

		EXPECT_NO_THROW(deserializer->Deserialize(*setupDes, nlohmann::json::to_bson(jsonCorruptedSetup)));
		EXPECT_TRUE(setupDes->GetTargets().empty());
	}

	// Test: Missing "name" field
	{
		auto jsonCorruptedSetup = jsonSetup;
		jsonCorruptedSetup["targets"][firstTargetUuid].erase("name");

		auto deserializer = CustomMetadata::SetupMetadataDeserializer::Create();
		CloudSetup::Ptr setupDes = std::make_shared<CloudSetup>();

		EXPECT_THROW(
			deserializer->Deserialize(*setupDes, nlohmann::json::to_bson(jsonCorruptedSetup)),
			std::exception
		);
	}

	// Test: Missing "position" field
	{
		auto jsonCorruptedSetup = jsonSetup;
		jsonCorruptedSetup["targets"][firstTargetUuid].erase("position");

		auto deserializer = CustomMetadata::SetupMetadataDeserializer::Create();
		CloudSetup::Ptr setupDes = std::make_shared<CloudSetup>();

		EXPECT_THROW(
			deserializer->Deserialize(*setupDes, nlohmann::json::to_bson(jsonCorruptedSetup)),
			std::exception
		);
	}

	// Test: Missing "type" field
	{
		auto jsonCorruptedSetup = jsonSetup;
		jsonCorruptedSetup["targets"][firstTargetUuid].erase("type");

		auto deserializer = CustomMetadata::SetupMetadataDeserializer::Create();
		CloudSetup::Ptr setupDes = std::make_shared<CloudSetup>();

		EXPECT_THROW(
			deserializer->Deserialize(*setupDes, nlohmann::json::to_bson(jsonCorruptedSetup)),
			std::exception
		);
	}

	// Test: Invalid type for "name" field
	{
		auto jsonCorruptedSetup = jsonSetup;
		jsonCorruptedSetup["targets"][firstTargetUuid]["name"] = 12345;  // Replace string with number

		auto deserializer = CustomMetadata::SetupMetadataDeserializer::Create();
		CloudSetup::Ptr setupDes = std::make_shared<CloudSetup>();

		EXPECT_THROW(
			deserializer->Deserialize(*setupDes, nlohmann::json::to_bson(jsonCorruptedSetup)),
			std::exception
		);
	}

	// Test: Missing "referencingObjectId" field
	{
		auto jsonCorruptedSetup = jsonSetup;
		jsonCorruptedSetup["targets"][firstTargetUuid].erase("referencingObjectId");

		auto deserializer = CustomMetadata::SetupMetadataDeserializer::Create();
		CloudSetup::Ptr setupDes = std::make_shared<CloudSetup>();

		EXPECT_THROW(
			deserializer->Deserialize(*setupDes, nlohmann::json::to_bson(jsonCorruptedSetup)),
			std::exception
		);
	}

	// Test: Valid data - successful deserialization
	{
		auto deserializer = CustomMetadata::SetupMetadataDeserializer::Create();
		CloudSetup::Ptr setupDes = std::make_shared<CloudSetup>();

		ASSERT_NO_THROW(deserializer->Deserialize(*setupDes, nlohmann::json::to_bson(jsonSetup)));
		CompareSetupCustomMetadata(*setup, *setupDes);
	}
}

TEST(CustomMetadataProcessingTests, ControlPointDataCorruptionDeserialization)
{
	using namespace Hexagon::Orion::Cloud::Model;

	CloudJob::Ptr job = CreateJob();

	auto serializer = CustomMetadata::JobMetadataSerializer::Create();
	const std::string serializedData = serializer->Serialize(*job);
	auto jsonJob = nlohmann::json::from_bson(nlohmann::json::to_bson(nlohmann::json::parse(serializedData)));

	ASSERT_TRUE(jsonJob.contains("controlPoints"));
	auto controlPointsArray = jsonJob["controlPoints"];
	ASSERT_FALSE(controlPointsArray.empty());

	// Test: Missing "controlPoints" object
	{
		auto jsonCorruptedJob = jsonJob;
		jsonCorruptedJob.erase("controlPoints");

		auto deserializer = CustomMetadata::JobMetadataDeserializer::Create();
		CloudJob::Ptr jobDes = std::make_shared<CloudJob>();

		EXPECT_THROW(
			deserializer->Deserialize(*jobDes, nlohmann::json::to_bson(jsonCorruptedJob)),
			std::exception
		);
	}

	// Test: Missing all objects inside "controlPoints"
	{
		auto jsonCorruptedJob = jsonJob;
		jsonCorruptedJob["controlPoints"] = {};

		auto deserializer = CustomMetadata::JobMetadataDeserializer::Create();
		CloudJob::Ptr jobDes = std::make_shared<CloudJob>();

		EXPECT_NO_THROW(deserializer->Deserialize(*jobDes, nlohmann::json::to_bson(jsonCorruptedJob)));
		EXPECT_TRUE(jobDes->GetControlPoints().empty());
	}

	// Test: Missing "id" field
	{
		auto jsonCorruptedJob = jsonJob;
		jsonCorruptedJob["controlPoints"][0].erase("id");

		auto deserializer = CustomMetadata::JobMetadataDeserializer::Create();
		CloudJob::Ptr jobDes = std::make_shared<CloudJob>();

		EXPECT_THROW(
			deserializer->Deserialize(*jobDes, nlohmann::json::to_bson(jsonCorruptedJob)),
			std::exception
		);
	}

	// Test: Missing "name" field
	{
		auto jsonCorruptedJob = jsonJob;
		jsonCorruptedJob["controlPoints"][0].erase("name");

		auto deserializer = CustomMetadata::JobMetadataDeserializer::Create();
		CloudJob::Ptr jobDes = std::make_shared<CloudJob>();

		EXPECT_THROW(
			deserializer->Deserialize(*jobDes, nlohmann::json::to_bson(jsonCorruptedJob)),
			std::exception
		);
	}

	// Test: Missing "position" field
	{
		auto jsonCorruptedJob = jsonJob;
		jsonCorruptedJob["controlPoints"][0].erase("position");

		auto deserializer = CustomMetadata::JobMetadataDeserializer::Create();
		CloudJob::Ptr jobDes = std::make_shared<CloudJob>();

		EXPECT_THROW(
			deserializer->Deserialize(*jobDes, nlohmann::json::to_bson(jsonCorruptedJob)),
			std::exception
		);
	}

	// Test: Invalid type for "name" field
	{
		auto jsonCorruptedJob = jsonJob;
		jsonCorruptedJob["controlPoints"][0]["name"] = 12345;  // Replace string with number

		auto deserializer = CustomMetadata::JobMetadataDeserializer::Create();
		CloudJob::Ptr jobDes = std::make_shared<CloudJob>();

		EXPECT_THROW(
			deserializer->Deserialize(*jobDes, nlohmann::json::to_bson(jsonCorruptedJob)),
			std::exception
		);
	}

	// Test: Invalid position data (missing x coordinate)
	{
		auto jsonCorruptedJob = jsonJob;
		jsonCorruptedJob["controlPoints"][0]["position"].erase("x");

		auto deserializer = CustomMetadata::JobMetadataDeserializer::Create();
		CloudJob::Ptr jobDes = std::make_shared<CloudJob>();

		EXPECT_THROW(
			deserializer->Deserialize(*jobDes, nlohmann::json::to_bson(jsonCorruptedJob)),
			std::exception
		);
	}

	// Test: Valid data - successful deserialization
	{
		auto deserializer = CustomMetadata::JobMetadataDeserializer::Create();
		CloudJob::Ptr jobDes = std::make_shared<CloudJob>();

		ASSERT_NO_THROW(deserializer->Deserialize(*jobDes, nlohmann::json::to_bson(jsonJob)));
		CompareJobCustomMetadata(*job, *jobDes);
	}
}

TEST(CustomMetadataProcessingTests, CloudTagSerializationWithSingleAttachment)
{
	using namespace Hexagon::Orion::Cloud::Model;

	CloudTag::Ptr tag = CreateTag(1, true);

	auto serializer = CustomMetadata::TagMetadataSerializer::Create();
	const std::string serializedData = serializer->Serialize(*tag);

	auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
	CloudTag::Ptr tagDeserialized = std::make_shared<CloudTag>();
	const auto &jsonObject = nlohmann::json::parse(serializedData);
	ASSERT_NO_THROW(deserializer->Deserialize(*tagDeserialized, nlohmann::json::to_bson(jsonObject)));

	CompareTagCustomMetadata(*tag, *tagDeserialized);
}

TEST(CustomMetadataProcessingTests, CloudTagSerializationWithNoAttachments)
{
	using namespace Hexagon::Orion::Cloud::Model;

	CloudTag::Ptr tag = CreateTag(0, true);

	auto serializer = CustomMetadata::TagMetadataSerializer::Create();
	const std::string serializedData = serializer->Serialize(*tag);

	auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
	CloudTag::Ptr tagDeserialized = std::make_shared<CloudTag>();
	const auto &jsonObject = nlohmann::json::parse(serializedData);
	ASSERT_NO_THROW(deserializer->Deserialize(*tagDeserialized, nlohmann::json::to_bson(jsonObject)));

	CompareTagCustomMetadata(*tag, *tagDeserialized);
	EXPECT_TRUE(tagDeserialized->GetAttachments().empty());
}

TEST(CustomMetadataProcessingTests, CloudTagSerializationWithNoThumbnail)
{
	using namespace Hexagon::Orion::Cloud::Model;

	CloudTag::Ptr tag = CreateTag(1, false);

	auto serializer = CustomMetadata::TagMetadataSerializer::Create();
	const std::string serializedData = serializer->Serialize(*tag);

	auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
	CloudTag::Ptr tagDeserialized = std::make_shared<CloudTag>();
	const auto &jsonObject = nlohmann::json::parse(serializedData);
	ASSERT_NO_THROW(deserializer->Deserialize(*tagDeserialized, nlohmann::json::to_bson(jsonObject)));

	CompareTagCustomMetadata(*tag, *tagDeserialized);
	EXPECT_TRUE(tagDeserialized->GetThumbnail().m_id.IsNull());
}

TEST(CustomMetadataProcessingTests, CloudTagSerializationWithMultipleAttachments)
{
	using namespace Hexagon::Orion::Cloud::Model;

	CloudTag::Ptr tag = CreateTag(5, true);

	auto serializer = CustomMetadata::TagMetadataSerializer::Create();
	const std::string serializedData = serializer->Serialize(*tag);

	auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
	CloudTag::Ptr tagDeserialized = std::make_shared<CloudTag>();
	const auto &jsonObject = nlohmann::json::parse(serializedData);
	ASSERT_NO_THROW(deserializer->Deserialize(*tagDeserialized, nlohmann::json::to_bson(jsonObject)));

	CompareTagCustomMetadata(*tag, *tagDeserialized);
	ASSERT_EQ(tagDeserialized->GetAttachments().size(), 5);
}

TEST(CustomMetadataProcessingTests, CloudTagSerializationWithNoThumbnailAndMultipleAttachments)
{
	using namespace Hexagon::Orion::Cloud::Model;

	CloudTag::Ptr tag = CreateTag(3, false);

	auto serializer = CustomMetadata::TagMetadataSerializer::Create();
	const std::string serializedData = serializer->Serialize(*tag);

	auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
	CloudTag::Ptr tagDeserialized = std::make_shared<CloudTag>();
	const auto &jsonObject = nlohmann::json::parse(serializedData);
	ASSERT_NO_THROW(deserializer->Deserialize(*tagDeserialized, nlohmann::json::to_bson(jsonObject)));

	CompareTagCustomMetadata(*tag, *tagDeserialized);
	EXPECT_TRUE(tagDeserialized->GetThumbnail().m_id.IsNull());
	ASSERT_EQ(tagDeserialized->GetAttachments().size(), 3);
}

TEST(CustomMetadataProcessingTests, CloudTagSerializationWithMultipleAttachmentsAndMultipleThumbnails)
{
	using namespace Hexagon::Orion::Cloud::Model;

	CloudTag::Ptr tag = CreateTag(4, true);

	// Ensure each attachment has a distinct thumbnail
	auto attachments = tag->GetAttachments();
	for (size_t i = 0; i < attachments.size(); ++i)
	{
		attachments[i].m_thumbnail = {
			Base::Uuid::Random(),
			"attachment_thumb_" + std::to_string(i) + ".png",
			static_cast<uint64_t>(200000 + i)
		};
	}
	tag->SetAttachments(attachments);

	auto serializer = CustomMetadata::TagMetadataSerializer::Create();
	const std::string serializedData = serializer->Serialize(*tag);

	auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
	CloudTag::Ptr tagDeserialized = std::make_shared<CloudTag>();
	const auto &jsonObject = nlohmann::json::parse(serializedData);
	ASSERT_NO_THROW(deserializer->Deserialize(*tagDeserialized, nlohmann::json::to_bson(jsonObject)));

	CompareTagCustomMetadata(*tag, *tagDeserialized);
	ASSERT_EQ(tagDeserialized->GetAttachments().size(), 4);
	for (size_t i = 0; i < tagDeserialized->GetAttachments().size(); ++i)
	{
		EXPECT_EQ(tagDeserialized->GetAttachments().at(i).m_thumbnail.m_name,
			"attachment_thumb_" + std::to_string(i) + ".png");
	}
}

TEST(CustomMetadataProcessingTests, TagCorruptedJsonDeserialization)
{
	using namespace Hexagon::Orion::Cloud::Model;

	CloudTag::Ptr tag = CreateTag(2, true);

	auto serializer = CustomMetadata::TagMetadataSerializer::Create();
	const std::string serializedData = serializer->Serialize(*tag);
	auto jsonTag = nlohmann::json::from_bson(nlohmann::json::to_bson(nlohmann::json::parse(serializedData)));

	// Test: Missing "thumbnail" object
	{
		auto jsonCorrupted = jsonTag;
		jsonCorrupted.erase("thumbnail");

		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		EXPECT_THROW(
			deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonCorrupted)),
			std::exception
		);
	}

	// Test: Missing "attachments" array
	{
		auto jsonCorrupted = jsonTag;
		jsonCorrupted.erase("attachments");

		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		EXPECT_THROW(
			deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonCorrupted)),
			std::exception
		);
	}

	// Test: Empty "attachments" array
	{
		auto jsonCorrupted = jsonTag;
		jsonCorrupted["attachments"] = nlohmann::json::array();

		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		EXPECT_NO_THROW(deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonCorrupted)));
		EXPECT_TRUE(tagDes->GetAttachments().empty());
	}

	// Test: Missing "uuid" in first attachment
	{
		auto jsonCorrupted = jsonTag;
		jsonCorrupted["attachments"][0].erase("uuid");

		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		EXPECT_THROW(
			deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonCorrupted)),
			std::exception
		);
	}

	// Test: Missing "originalId" in first attachment
	{
		auto jsonCorrupted = jsonTag;
		jsonCorrupted["attachments"][0].erase("originalId");

		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		EXPECT_THROW(
			deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonCorrupted)),
			std::exception
		);
	}

	// Test: Missing "mimeType" in first attachment
	{
		auto jsonCorrupted = jsonTag;
		jsonCorrupted["attachments"][0].erase("mimeType");

		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		EXPECT_THROW(
			deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonCorrupted)),
			std::exception
		);
	}

	// Test: Missing "fileReference" in first attachment
	{
		auto jsonCorrupted = jsonTag;
		jsonCorrupted["attachments"][0].erase("fileReference");

		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		EXPECT_THROW(
			deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonCorrupted)),
			std::exception
		);
	}

	// Test: Missing "thumbnailProperties" in first attachment
	{
		auto jsonCorrupted = jsonTag;
		jsonCorrupted["attachments"][0].erase("thumbnailProperties");

		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		EXPECT_THROW(
			deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonCorrupted)),
			std::exception
		);
	}

	// Test: Missing "id" inside thumbnail
	{
		auto jsonCorrupted = jsonTag;
		jsonCorrupted["thumbnail"].erase("id");

		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		EXPECT_THROW(
			deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonCorrupted)),
			std::exception
		);
	}

	// Test: Missing "name" inside thumbnail
	{
		auto jsonCorrupted = jsonTag;
		jsonCorrupted["thumbnail"].erase("name");

		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		EXPECT_THROW(
			deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonCorrupted)),
			std::exception
		);
	}

	// Test: Invalid type for "mimeType" field (number instead of string)
	{
		auto jsonCorrupted = jsonTag;
		jsonCorrupted["attachments"][0]["mimeType"] = 12345;

		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		EXPECT_THROW(
			deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonCorrupted)),
			std::exception
		);
	}

	// Test: Missing "checksum" inside fileReference of first attachment
	{
		auto jsonCorrupted = jsonTag;
		jsonCorrupted["attachments"][0]["fileReference"].erase("checksum");

		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		EXPECT_THROW(
			deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonCorrupted)),
			std::exception
		);
	}

	// Test: Valid data - successful deserialization
	{
		auto deserializer = CustomMetadata::TagMetadataDeserializer::Create();
		CloudTag::Ptr tagDes = std::make_shared<CloudTag>();

		ASSERT_NO_THROW(deserializer->Deserialize(*tagDes, nlohmann::json::to_bson(jsonTag)));
		CompareTagCustomMetadata(*tag, *tagDes);
	}
}

// TODO: Tests for json deserialization
// TODO: Test more complex structures (especially for jobs)
