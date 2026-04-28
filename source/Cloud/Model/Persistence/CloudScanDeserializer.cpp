//------------------------------------------------------------
// Name: CloudScanDeserializer.cpp
//
// Description: CloudScanDeserializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudScanDeserializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudScan.h"
#include "Base/Logger.h"
#include <nlohmann/json.hpp>
#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	CloudScanDeserializer::Ptr CloudScanDeserializer::Create()
	{
		return std::make_shared<CloudScanDeserializer>();
	}

	inline Helpers::Math::Matrix4f ToMatrix4f(const nlohmann::json &matrixJson)
	{
		Helpers::Math::Matrix4f matrix;
		if (!matrixJson.is_array() || matrixJson.size() != matrix.length())
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[CloudScanDeserializer] invalid matrix size, returning unitary matrix");

			return Helpers::Math::Matrix4f{1.0f};
		}

		int i = 0;
		for (const auto &col : matrixJson)
		{
			int j = 0;
			for (const auto &row : col)
			{
				matrix[i][j] =  row.get<float>();
				++j;
			}
			++i;
		}
		return matrix;
	}

	inline void FillFiles(Files &files, const nlohmann::json &filesJson)
	{
		if (filesJson.is_array())
		{
			for (const auto &file : filesJson)
			{
				FileRepresentation fileObj;
				fileObj.m_referencedAsset = file[kAssetId].get<std::string>();
				fileObj.m_localFileReference = file[kFileName].get<std::string>();
				fileObj.m_checksum = file[kChecksum].get<std::string>();
				fileObj.m_size = file[kFileSize].get<size_t>();
				files.emplace_back(fileObj);
			}
		}
	}

	inline void FillPanorama(CloudScan &cloudScan, const nlohmann::json &panorama)
	{
		if (panorama.contains(kType) && panorama.contains(kFiles))
		{
			CloudScan::Panorama panoramaObj;
			panoramaObj.m_type = static_cast<CloudScan::PanoramaType>(panorama[kType].get<int>());
			const auto &files = panorama[kFiles];
			FillFiles(panoramaObj.m_files, files);
			cloudScan.SetPanorama(panoramaObj);
		}
	}

	inline void FillRawImages(CloudScan &cloudScan, const nlohmann::json &rawImages)
	{
		if (!rawImages.is_array())
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[CloudScanDeserializer] Raw images data is not an array");
			return;
		}

		for (const auto &rawImage : rawImages)
		{
			try
			{
				CloudScan::RawImage rawImageObj;
				rawImageObj.m_intrinsicsParameters = ToMatrix4f(rawImage[kIntrinsicsParameters]);
				rawImageObj.m_extrinsicsParameters = ToMatrix4f(rawImage[kExtrinsicsParameters]);
				rawImageObj.m_width = rawImage[kWidth].get<int>();
				rawImageObj.m_height = rawImage[kHeight].get<int>();
				rawImageObj.m_rangeMin = rawImage[kRangeMin].get<float>();
				rawImageObj.m_exposure = rawImage[kExposure].get<int>();
				rawImageObj.m_azimuth = rawImage[kAzimuth].get<float>();
				const auto &files = rawImage[kFiles];
				FillFiles(rawImageObj.m_files, files);
				cloudScan.AddRawImage(rawImageObj);
			}
			catch (const std::runtime_error &e)
			{
				continue; // Skip this raw image if validation fails
			}
		}
	}


	inline void FillPointClouds(CloudScan &cloudScan, const nlohmann::json &pointClouds)
	{
		if (!pointClouds.is_array())
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[CloudScanDeserializer] Point clouds array is empty");
			return;
		}
		for (const auto &pointCloud : pointClouds)
		{
			if (pointCloud.contains(kType))
			{
				CloudScan::PointCloud pointCloudObj;
				const auto type = static_cast<CloudScan::PointCloudContainerType>(pointCloud[kType].get<int>());
				pointCloudObj.m_containerType = type;

				if (pointCloud.contains(kPlanarResolution))
				{
					const auto &planarResolution = pointCloud[kPlanarResolution];
					pointCloudObj.m_planarResolution.m_horizontal = planarResolution[kHorizontal].get<int>();
					pointCloudObj.m_planarResolution.m_vertical = planarResolution[kVertical].get<int>();
				}
				if (pointCloud.contains(kFiles))
				{
					const auto &files = pointCloud[kFiles];
					FillFiles(pointCloudObj.m_files, files);
				}
				pointCloudObj.m_isFinalized = pointCloud[kIsFinalized].get<bool>();
				pointCloudObj.m_isSynchronized = pointCloud[kIsSynchronized].get<bool>();
				cloudScan.AddOrUpdatePointCloud(pointCloudObj);
			}
			else
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[CloudScanDeserializer] Point cloud type is not specified");
			}
		}
	}

	std::shared_ptr<CloudObject> CloudScanDeserializer::DeserializeFromString(const std::string &jsonString)
	{
		try
		{
			nlohmann::json jsonObject = nlohmann::json::parse(jsonString);

			// Create new CloudScan object
			auto cloudScan = std::make_shared<CloudScan>();

			// Deserialize CloudObject base fields
			cloudScan->SetId(Base::Uuid(jsonObject[kId].get<std::string>()));
			cloudScan->SetLocalId(Base::Uuid(jsonObject[kLocalId].get<std::string>()));
			cloudScan->SetOriginalId(Base::Uuid(jsonObject[kOriginalId].get<std::string>()));
			cloudScan->SetModificationTime(jsonObject[kModificationTime].get<uint64_t>());
			cloudScan->SetCascadeModificationTime(jsonObject[kCascadeModificationTime].get<uint64_t>());
			cloudScan->SetName(jsonObject[kName].get<std::string>());
			cloudScan->SetDescription(jsonObject[kDescription].get<std::string>());
			cloudScan->SetOwner(jsonObject[kOwner].get<std::string>());
			cloudScan->SetVisible(jsonObject[kIsVisible].get<bool>());
			cloudScan->SetDeleted(jsonObject[kIsDeleted].get<bool>());
			cloudScan->SetHasLocalModifications(jsonObject[kHasLocalModifications].get<bool>());
			cloudScan->SetCustomMetadataVersion(jsonObject[kCustomMetadataVersion].get<int>());
			cloudScan->SetCustomMetadataId(Base::Uuid(jsonObject[kCustomMetadataId].get<std::string>()));

			// Deserialize remote IDs
			if (jsonObject.contains(kRemoteIds))
			{
				for (const auto &[owner, uuidJson] : jsonObject[kRemoteIds].items())
				{
					cloudScan->SetRemoteId(owner, Base::Uuid(uuidJson.get<std::string>()));
				}
			}

			// Deserialize CloudScan-specific fields
			cloudScan->SetParentSetupId(Base::Uuid(jsonObject[kSetupId].get<std::string>()));

			if (jsonObject.contains(kScanDataAssetId))
			{
				cloudScan->SetScanDataAssetId(Base::Uuid(jsonObject[kScanDataAssetId].get<std::string>()));
			}

			if (jsonObject.contains(kScanType))
			{
				cloudScan->SetScanType(static_cast<CloudScan::ScanType>(jsonObject[kScanType].get<int>()));
			}

			// Deserialize scanner settings
			if (jsonObject.contains(kScannerSettings))
			{
				const auto &settingsJson = jsonObject[kScannerSettings];
				CloudScan::ScannerSettings settings;
				settings.m_scanDensity = settingsJson[kScanDensity].get<std::string>();
				settings.m_panoramaMode = settingsJson[kPanoramaMode].get<std::string>();
				settings.m_exposure = settingsJson[kExposure].get<int>();
				settings.m_irEmissivity = settingsJson[kIrEmissivity].get<float>();
				settings.m_irGain = settingsJson[kIrGain].get<std::string>();
				cloudScan->SetScannerSettings(settings);
			}

			// Deserialize point clouds
			if (jsonObject.contains(kPointClouds))
			{
				FillPointClouds(*cloudScan, jsonObject[kPointClouds]);
			}

			// Deserialize panorama
			if (jsonObject.contains(kPanorama))
			{
				FillPanorama(*cloudScan, jsonObject[kPanorama]);
			}

			if (jsonObject.contains(kRawImages))
			{
				FillRawImages(*cloudScan, jsonObject[kRawImages]);
			}

			return cloudScan;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudScan: {}", e.what());
			return nullptr;
		}
	}

	std::shared_ptr<CloudObject> CloudScanDeserializer::DeserializeFromFile(const std::filesystem::path &filePath)
	{
		try
		{
			std::ifstream file(filePath);
			if (!file.is_open())
			{
				Base::Logger::Log(Base::LogLevel::Error, "Failed to open file for reading: {}", filePath.string());
				return nullptr;
			}
			std::string jsonString((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
			file.close();
			return DeserializeFromString(jsonString);
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudScan from file: {}", e.what());
			return nullptr;
		}
	}
}
