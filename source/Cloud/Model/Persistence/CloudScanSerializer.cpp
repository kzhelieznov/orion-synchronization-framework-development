//------------------------------------------------------------
// Name: CloudScanSerializer.cpp
//
// Description: CloudScanSerializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudScanSerializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudScan.h"
#include "Base/Logger.h"
#include <nlohmann/json.hpp>
#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	namespace
	{
		template <typename MatrixType>
		void MatrixToJson(nlohmann::json &destinationArray, const MatrixType &matrix)
		{
			for (int col = 0; col < matrix.length(); ++col)
			{
				nlohmann::json rowArray = nlohmann::json::array();
				for (int row = 0; row < matrix[col].length(); ++row)
				{
					rowArray.push_back(matrix[col][row]);
				}
				destinationArray.push_back(rowArray);
			}
		}

		inline void FillFiles(nlohmann::json &files, const Files &filesObj)
		{
			for (const auto &file : filesObj)
			{
				nlohmann::json fileJson;
				fileJson[kAssetId] = file.m_referencedAsset.ToString();
				fileJson[kFileName] = file.m_localFileReference.string();
				fileJson[kFileSize] = file.m_size;
				fileJson[kChecksum] = file.m_checksum;
				files.push_back(fileJson);
			}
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

			nlohmann::json pointCloud;
			for (const auto &provider : providers)
			{
				try
				{
					const auto &pointCloudObj = (cloudScan.*provider)();
					nlohmann::json planarResolution;
					pointCloud[kType] = pointCloudObj.m_containerType;
					planarResolution[kHorizontal] = pointCloudObj.m_planarResolution.m_horizontal;
					planarResolution[kVertical] = pointCloudObj.m_planarResolution.m_vertical;
					pointCloud[kPlanarResolution] = planarResolution;
					pointCloud[kIsFinalized] = pointCloudObj.m_isFinalized;
					pointCloud[kIsSynchronized] = pointCloudObj.m_isSynchronized;
					nlohmann::json files = nlohmann::json::array();
					FillFiles(files, pointCloudObj.m_files);
					pointCloud[kFiles] = files;
					pointClouds.push_back(pointCloud);
				}
				catch (const std::exception &e)
				{
				}
			}
		}
	}

	CloudScanSerializer::Ptr CloudScanSerializer::Create()
	{
		return std::make_shared<CloudScanSerializer>();
	}

	std::string CloudScanSerializer::SerializeToString(const CloudObject &cloudObject)
	{
		const auto &cloudScan = static_cast<const CloudScan &>(cloudObject);
		nlohmann::json jsonObject;

		// Serialize CloudObject base fields
		jsonObject[kType] = static_cast<int>(cloudScan.GetType());
		jsonObject[kId] = cloudScan.GetId().ToString();
		jsonObject[kLocalId] = cloudScan.GetLocalId().ToString();
		jsonObject[kOriginalId] = cloudScan.GetOriginalId().ToString();
		jsonObject[kModificationTime] = cloudScan.GetModificationTime();
		jsonObject[kCascadeModificationTime] = cloudScan.GetCascadeModificationTime();
		jsonObject[kName] = cloudScan.GetName();
		jsonObject[kDescription] = cloudScan.GetDescription();
		jsonObject[kOwner] = cloudScan.GetOwner();
		jsonObject[kIsVisible] = cloudScan.IsVisible();
		jsonObject[kIsDeleted] = cloudScan.IsDeleted();
		jsonObject[kHasLocalModifications] = cloudScan.HasLocalModifications();
		jsonObject[kCustomMetadataVersion] = cloudScan.GetCustomMetadataVersion();
		jsonObject[kCustomMetadataId] = cloudScan.GetCustomMetadataId().ToString();

		// Serialize remote IDs
		nlohmann::json remoteIds = nlohmann::json::object();
		for (const auto &[owner, uuid] : cloudScan.GetRemoteIds())
		{
			remoteIds[owner] = uuid.ToString();
		}
		jsonObject[kRemoteIds] = remoteIds;

		// Serialize CloudScan-specific fields
		jsonObject[kSetupId] = cloudScan.GetParentSetupId().ToString();
		jsonObject[kScanDataAssetId] = cloudScan.GetScanDataAssetId().ToString();
		jsonObject[kScanType] = static_cast<int>(cloudScan.GetScanType());

		// Serialize scanner settings
		const auto &scannerSettings = cloudScan.GetScannerSettings();
		jsonObject[kScannerSettings] = {
			{kScanDensity, scannerSettings.m_scanDensity},
			{kPanoramaMode, scannerSettings.m_panoramaMode},
			{kExposure, scannerSettings.m_exposure},
			{kIrEmissivity, scannerSettings.m_irEmissivity},
			{kIrGain, scannerSettings.m_irGain}
		};

		// Serialize point clouds
		nlohmann::json pointClouds = nlohmann::json::array();
		FillPointClouds(pointClouds, cloudScan);

		jsonObject[kPointClouds] = pointClouds;

		// Serialize panorama
		const auto &panoramaObj = cloudScan.GetPanorama();
		nlohmann::json panorama;

		panorama[kType] = panoramaObj.m_type;
		{
			nlohmann::json files = nlohmann::json::array();
			FillFiles(files, panoramaObj.m_files);
			panorama[kFiles] = files;
		}
		jsonObject[kPanorama] = panorama;

		nlohmann::json rawImages = nlohmann::json::array();
		const auto &rawImagesObj = cloudScan.GetRawImages();
		for (const auto &rawImageObj : rawImagesObj)
		{
			nlohmann::json rawImage;
			nlohmann::json intrinsicsParameters = nlohmann::json::array();
			nlohmann::json extrinsicsParameters = nlohmann::json::array();
			MatrixToJson(intrinsicsParameters, rawImageObj.m_intrinsicsParameters);
			MatrixToJson(extrinsicsParameters, rawImageObj.m_extrinsicsParameters);
			rawImage[kIntrinsicsParameters] = intrinsicsParameters;
			rawImage[kExtrinsicsParameters] = extrinsicsParameters;
			rawImage[kWidth] = rawImageObj.m_width;
			rawImage[kHeight] = rawImageObj.m_height;
			rawImage[kRangeMin] = rawImageObj.m_rangeMin;
			rawImage[kExposure] = rawImageObj.m_exposure;
			rawImage[kAzimuth] = rawImageObj.m_azimuth;
			{
				nlohmann::json files = nlohmann::json::array();
				FillFiles(files, rawImageObj.m_files);
				rawImage[kFiles] = files;
			}
			rawImages.push_back(rawImage);
		}
		jsonObject[kRawImages] = rawImages;

		return jsonObject.dump(4);
	}

	bool CloudScanSerializer::SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath)
	{
		try
		{
			std::string jsonString = SerializeToString(cloudObject);
			std::ofstream file(filePath);
			if (!file.is_open())
			{
				Base::Logger::Log(Base::LogLevel::Error, "Failed to open file for writing: {}", filePath.string());
				return false;
			}
			file << jsonString;
			file.close();
			return true;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to serialize CloudScan to file: {}", e.what());
			return false;
		}
	}
}
