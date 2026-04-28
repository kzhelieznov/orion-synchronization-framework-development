//------------------------------------------------------------
// Name: ScanMetadataDeserializer.cpp
//
// Description: ScanMetadataDeserializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Uuid.h"
#include "Base/Logger.h"
#include "Helpers/Json.h"

#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudScan.h"
#include "Cloud/Model/CustomMetadata/ScanMetadataDeserializer.h"
#include "Cloud/Model/CustomMetadata/ScanMetadata.h"

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	struct ScanMetadataDeserializer::Impl
	{
		Impl()
		{

		}

		static FileRepresentation FileRepresentationFromJsonThrow(const Helpers::Json::Reader &reader)
		{
			FileRepresentation fileObj;
			fileObj.m_referencedAsset = reader.ReadObjectThrow<std::string>(kAssetId);
			fileObj.m_localFileReference = reader.ReadObjectThrow<std::string>(kFilename);
			fileObj.m_checksum = reader.ReadObjectThrow<std::string>(kChecksum);
			fileObj.m_size = reader.ReadObjectThrow<size_t>(kSize);
			return fileObj;
		}

		inline void ReadPointCloudsThrow(CloudScan &cloudScan, const Helpers::Json::Reader &reader)
		{
			auto pointClouds = reader.ReadArrayObjectThrow<CloudScan::PointCloud>(kPointClouds,
				[](const Helpers::Json::Reader &pcReader) -> CloudScan::PointCloud
				{
					CloudScan::PointCloud pointCloudObj;
					pointCloudObj.m_containerType = pcReader.ReadObjectThrow<CloudScan::PointCloudContainerType>(kType);

					{
						auto planarJson = pcReader.ReadObjectThrow(kPlanarResolution);
						Helpers::Json::Reader planarReader{ planarJson };
						pointCloudObj.m_planarResolution.m_horizontal = planarReader.ReadObjectThrow<int>(kHorizontal);
						pointCloudObj.m_planarResolution.m_vertical = planarReader.ReadObjectThrow<int>(kVertical);
					}

					auto files = pcReader.ReadArrayObjectThrow<FileRepresentation>(kFiles, FileRepresentationFromJsonThrow);
					pointCloudObj.m_files = std::move(files);

					pointCloudObj.m_isFinalized = pcReader.ReadObjectThrow<bool>(kFinalized);
					return pointCloudObj;
				});

			for (auto &pc : pointClouds)
			{
				cloudScan.AddOrUpdatePointCloud(pc);
			}
		}

		inline void ReadPanoramaThrow(CloudScan &cloudScan, const Helpers::Json::Reader &reader)
		{
			auto panoramaJson = reader.ReadObjectThrow(kPanorama);
			Helpers::Json::Reader panoramaReader{ panoramaJson };

			CloudScan::Panorama panoramaObj;
			panoramaObj.m_type = panoramaReader.ReadObjectThrow<CloudScan::PanoramaType>(kType);

			auto files = panoramaReader.ReadArrayObjectThrow<FileRepresentation>(kFiles, FileRepresentationFromJsonThrow);
			panoramaObj.m_files = std::move(files);

			cloudScan.SetPanorama(panoramaObj);
		}

		inline void ReadRawImagesThrow(CloudScan &cloudScan, const Helpers::Json::Reader &reader)
		{
			auto rawImages = reader.ReadArrayObjectThrow<CloudScan::RawImage, Helpers::Json::Reader::ErrorFlow::Skip>(kRawImages,
				[](const Helpers::Json::Reader &rawImageReader) -> CloudScan::RawImage
				{
					CloudScan::RawImage rawImageObj;

					rawImageObj.m_intrinsicsParameters = rawImageReader.ReadObjectThrow<Helpers::Math::Matrix4f>(kIntrinsicsParameters);
					rawImageObj.m_extrinsicsParameters = rawImageReader.ReadObjectThrow<Helpers::Math::Matrix4f>(kExtrinsicsParameters);

					rawImageObj.m_width = rawImageReader.ReadObjectThrow<int>(kWidth);
					rawImageObj.m_height = rawImageReader.ReadObjectThrow<int>(kHeight);
					rawImageObj.m_rangeMin = rawImageReader.ReadObjectThrow<float>(kRangeMin);
					rawImageObj.m_exposure = rawImageReader.ReadObjectThrow<int>(kExposure);
					rawImageObj.m_azimuth = rawImageReader.ReadObjectThrow<float>(kAzimuth);

					auto files = rawImageReader.ReadArrayObjectThrow<FileRepresentation>(kFiles, FileRepresentationFromJsonThrow);
					rawImageObj.m_files = std::move(files);

					return rawImageObj;
				});

			for (auto &rawImage : rawImages)
			{
				cloudScan.AddRawImage(rawImage);
			}
		}

		void Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData)
		{
			auto &cloudScan = static_cast<CloudScan &>(destination);
			const auto jsonObject = nlohmann::json::from_bson(jsonData);

			Helpers::Json::Reader reader{ jsonObject };

			try
			{
				std::string owner = reader.ReadObjectThrow<std::string>(kOwner);
				Base::Uuid remoteId = reader.ReadObjectThrow<Base::Uuid>(kRemoteId);
				auto scanType = reader.ReadObjectThrow<CloudScan::ScanType>(kScanType);

				cloudScan.SetOwner(owner);
				cloudScan.SetRemoteId(owner, remoteId);
				cloudScan.SetScanType(scanType);

				{
					auto settingsJson = reader.ReadObjectThrow(kScannerSettings);
					Helpers::Json::Reader settingsReader{ settingsJson };

					CloudScan::ScannerSettings scannerSettings;
					scannerSettings.m_scanDensity = settingsReader.ReadObjectThrow<std::string>(ScannerSettings::kScanDensity);
					scannerSettings.m_panoramaMode = settingsReader.ReadObjectThrow<std::string>(ScannerSettings::kPanoramaMode);
					scannerSettings.m_exposure = settingsReader.ReadObjectThrow<int>(ScannerSettings::kExposure);
					scannerSettings.m_irEmissivity = settingsReader.ReadObjectThrow<float>(ScannerSettings::kIrEmissivity);
					scannerSettings.m_irGain = settingsReader.ReadObjectThrow<std::string>(ScannerSettings::kIrGain);
					cloudScan.SetScannerSettings(scannerSettings);
				}

				ReadPointCloudsThrow(cloudScan, reader);
				ReadPanoramaThrow(cloudScan, reader);
				ReadRawImagesThrow(cloudScan, reader);
			}
			catch (const Helpers::Json::JsonException &e)
			{
				const std::string errorMsg = std::format("[ScanMetadataDeserializer] Invalid JSON data: '{}' key not found", e.GetField());
				Base::Logger::Log(Base::LogLevel::Warning, errorMsg);
				throw std::runtime_error(errorMsg);
			}
		}

	};

	ScanMetadataDeserializer::ScanMetadataDeserializer() : m_pImpl(std::make_unique<Impl>())
	{
	}

	ScanMetadataDeserializer::~ScanMetadataDeserializer() = default;

	ScanMetadataDeserializer::Ptr ScanMetadataDeserializer::Create()
	{
		return Ptr(new ScanMetadataDeserializer());
	}

	void ScanMetadataDeserializer::Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData)
	{
		return m_pImpl->Deserialize(destination, jsonData);
	}
}
