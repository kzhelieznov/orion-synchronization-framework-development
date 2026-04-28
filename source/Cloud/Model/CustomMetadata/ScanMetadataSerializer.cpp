//------------------------------------------------------------
// Name: ScanMetadataSerializer.cpp
//
// Description: ScanMetadataSerializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Helpers/Json.h"
#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudScan.h"
#include "Cloud/Model/CustomMetadata/ScanMetadataSerializer.h"
#include "Cloud/Model/CustomMetadata/ScanMetadata.h"
#include <nlohmann/json.hpp>


namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	struct ScanMetadataSerializer::Impl
	{
		Impl()
		{

		}

		static nlohmann::json ToJson(const FileRepresentation &file)
		{
			nlohmann::json fileJson;
			fileJson[kAssetId] = file.m_referencedAsset.ToString();
			fileJson[kFilename] = file.m_localFileReference.filename().string();
			fileJson[kSize] = file.m_size;
			fileJson[kChecksum] = file.m_checksum;
			return fileJson;
		}

		inline nlohmann::json ToJson(const CloudScan::ScannerSettings &scannerSettingsObj)
		{
			nlohmann::json scannerSettings;
			scannerSettings[ScannerSettings::kScanDensity] = scannerSettingsObj.m_scanDensity;
			scannerSettings[ScannerSettings::kPanoramaMode] = scannerSettingsObj.m_panoramaMode;
			scannerSettings[ScannerSettings::kExposure] = scannerSettingsObj.m_exposure;
			scannerSettings[ScannerSettings::kIrGain] = scannerSettingsObj.m_irGain;
			scannerSettings[ScannerSettings::kIrEmissivity] = scannerSettingsObj.m_irEmissivity;
			return scannerSettings;
		}

		inline nlohmann::json ToJson(const CloudScan::PointCloud &pointCloudObj)
		{
			nlohmann::json pointCloud;
			nlohmann::json planarResolution;
			pointCloud[kType] = pointCloudObj.m_containerType;
			planarResolution[kHorizontal] = pointCloudObj.m_planarResolution.m_horizontal;
			planarResolution[kVertical] = pointCloudObj.m_planarResolution.m_vertical;
			pointCloud[kPlanarResolution] = planarResolution;
			pointCloud[kFinalized] = pointCloudObj.m_isFinalized;
			pointCloud[kFiles] = Helpers::Json::ToJsonArray(pointCloudObj.m_files,
				static_cast<nlohmann::json(*)(const FileRepresentation &)>(ToJson));
			return pointCloud;
		}

		inline nlohmann::json ToJson(const CloudScan::Panorama &panoramaObj)
		{
			nlohmann::json panorama;
			panorama[kType] = panoramaObj.m_type;
			panorama[kFiles] = Helpers::Json::ToJsonArray(panoramaObj.m_files,
				static_cast<nlohmann::json(*)(const FileRepresentation &)>(ToJson));
			return panorama;
		}

		static nlohmann::json ToJson(const CloudScan::RawImage &rawImageObj)
		{
			nlohmann::json rawImage;
			rawImage[kIntrinsicsParameters] = Helpers::Json::ToJson(rawImageObj.m_intrinsicsParameters);
			rawImage[kExtrinsicsParameters] = Helpers::Json::ToJson(rawImageObj.m_extrinsicsParameters);
			rawImage[kWidth] = rawImageObj.m_width;
			rawImage[kHeight] = rawImageObj.m_height;
			rawImage[kRangeMin] = rawImageObj.m_rangeMin;
			rawImage[kExposure] = rawImageObj.m_exposure;
			rawImage[kAzimuth] = rawImageObj.m_azimuth;
			rawImage[kFiles] = Helpers::Json::ToJsonArray(rawImageObj.m_files, ToJson);
			return rawImage;
		}

		inline void FillPointClouds(nlohmann::json &pointClouds, const CloudScan &cloudScan)
		{
			std::vector<const CloudScan::PointCloud& (CloudScan::*)() const> providers =
			{
				&CloudScan::GetLwpo,
				&CloudScan::GetHspc,
				&CloudScan::GetE57,
				&CloudScan::GetRaw
			};

			for (const auto &provider : providers)
			{
				try
				{
					const auto &pointCloudObj = (cloudScan.*provider)();
					pointClouds.push_back(ToJson(pointCloudObj));
				}
				catch (const std::exception &e)
				{
					Base::Logger::Log(Base::LogLevel::Info, "No point cloud data {}", std::string(e.what()));
				}
			}
		}

		std::string Serialize(const CloudObject &cloudObject)
		{
			const auto &cloudScan = static_cast<const CloudScan &>(cloudObject);

			nlohmann::json jsonObject;
			jsonObject[kScanType] = static_cast<int>(cloudScan.GetScanType());
			jsonObject[kOwner] = cloudScan.GetOwner();
			jsonObject[kRemoteId] = Helpers::Json::ToJson(cloudScan.GetOwnedRemoteId());
			jsonObject[kScannerSettings] = ToJson(cloudScan.GetScannerSettings());

			nlohmann::json pointClouds = nlohmann::json::array();
			// TODO: After reworking point clouds structure, use ToJsonArray for serialization
			FillPointClouds(pointClouds, cloudScan);
			jsonObject[kPointClouds] = pointClouds;

			jsonObject[kPanorama] = ToJson(cloudScan.GetPanorama());
			jsonObject[kRawImages] = Helpers::Json::ToJsonArray(cloudScan.GetRawImages(), ToJson);

			return jsonObject.dump();
		}

	};

	ScanMetadataSerializer::ScanMetadataSerializer() : m_pImpl(std::make_unique<Impl>())
	{
	}

	ScanMetadataSerializer::~ScanMetadataSerializer() = default;

	ScanMetadataSerializer::Ptr ScanMetadataSerializer::Create()
	{
		return Ptr(new ScanMetadataSerializer());
	}

	std::string ScanMetadataSerializer::Serialize(const CloudObject &cloudObject)
	{
		return m_pImpl->Serialize(cloudObject);
	}
}

