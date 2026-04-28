//------------------------------------------------------------
// Name: CloudScan.h
//
// Description: Header for CloudSetup class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_CLOUD_SCAN_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CLOUD_SCAN_H__

#include "CloudObject.h"
#include "Helpers/MathTypes.h"

#include <filesystem>
#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudScan : public CloudObject
	{
	public:
		enum class ScanType
		{
			FullDome,
			Target,
			Window
		};

		enum class PointCloudContainerType
		{
			LWPO,
			HSPC,
			RAW,
			E57
		};

		enum class PanoramaType
		{
			Camera,
			HDR,
			IR,
			DisplayIR,
			ScanIntensity,
			ScanDepth,
			DepthMask
		};

		struct ScannerSettings
		{
			std::string m_scanDensity;
			std::string m_panoramaMode;
			int m_exposure;
			float m_irEmissivity;
			std::string m_irGain;

			bool operator==(const ScannerSettings &other) const
			{
				return m_exposure == other.m_exposure &&
				       m_irEmissivity == other.m_irEmissivity &&
				       m_scanDensity == other.m_scanDensity &&
				       m_panoramaMode == other.m_panoramaMode &&
				       m_irGain == other.m_irGain;
			}
		};

		struct PointCloudPlanarResolution
		{
			int m_horizontal;
			int m_vertical;

			bool operator==(const PointCloudPlanarResolution &other) const
			{
				return m_horizontal == other.m_horizontal && m_vertical == other.m_vertical;
			}
		};

		struct PointCloud
		{
			PointCloudContainerType m_containerType;
			PointCloudPlanarResolution m_planarResolution;
			Files m_files;
			bool m_isFinalized = false;
			bool m_isSynchronized = false;

			bool operator==(const PointCloud &other) const
			{
				return m_containerType == other.m_containerType &&
				       m_planarResolution == other.m_planarResolution &&
				       m_files == other.m_files &&
				       m_isFinalized == other.m_isFinalized &&
				       m_isSynchronized == other.m_isSynchronized;
			}
		};

		struct Panorama
		{
			PanoramaType m_type;
			Files m_files;

			bool operator==(const Panorama &other) const
			{
				return m_type == other.m_type && m_files == other.m_files;
			}
		};

		struct RawImage
		{
			Helpers::Math::Matrix4f m_intrinsicsParameters;
			Helpers::Math::Matrix4f m_extrinsicsParameters;
			int m_width;
			int m_height;
			float m_rangeMin;
			int m_exposure;
			float m_azimuth;
			Files m_files;

			bool operator==(const RawImage &other) const
			{
				return m_intrinsicsParameters == other.m_intrinsicsParameters &&
				m_extrinsicsParameters == other.m_extrinsicsParameters &&
				m_width == other.m_width &&
				m_height == other.m_height &&
				m_rangeMin == other.m_rangeMin &&
				m_exposure == other.m_exposure &&
				m_azimuth == other.m_azimuth &&
				m_files == other.m_files;
			}
		};
		using RawImages = std::vector<RawImage>;

		using Ptr = std::shared_ptr<CloudScan>;
		using CPtr = std::shared_ptr<const CloudScan>;

		CloudScan();

		inline const PointCloud &GetPointCloudByType(PointCloudContainerType type) const
		{
			const auto it = std::find_if(m_pointClouds.cbegin(), m_pointClouds.cend(),
				[type](const PointCloud &pc) { return pc.m_containerType == type; });
			if (it != m_pointClouds.cend())
			{
				return *it;
			}
			throw std::runtime_error("Point cloud of specified type not found");
		}

		inline PointCloud &GetPointCloudByType(PointCloudContainerType type)
		{
			auto it = std::find_if(m_pointClouds.begin(), m_pointClouds.end(),
				[type](const PointCloud &pc) { return pc.m_containerType == type; });
			if (it != m_pointClouds.end())
			{
				return *it;
			}
			throw std::runtime_error("Point cloud of specified type not found");
		}

		const Base::Uuid &GetParentSetupId() const
		{
			return m_setupId;
		}

		const Base::Uuid &GetScanDataAssetId() const
		{
			return m_scanDataAssetId;
		}

		ScanType GetScanType() const
		{
			return m_scanType;
		}

		const ScannerSettings &GetScannerSettings() const
		{
			return m_scannerSettings;
		}

		const PointCloud &GetLwpo() const
		{
			return GetPointCloudByType(PointCloudContainerType::LWPO);
		}

		const PointCloud &GetRaw() const
		{
			return GetPointCloudByType(PointCloudContainerType::RAW);
		}

		const PointCloud &GetHspc() const
		{
			return GetPointCloudByType(PointCloudContainerType::HSPC);
		}

		const PointCloud &GetE57() const
		{
			return GetPointCloudByType(PointCloudContainerType::E57);
		}

		const Panorama &GetPanorama() const
		{
			return m_panorama;
		}

		const RawImages &GetRawImages() const
		{
			return m_rawImages;
		}

		void SetParentSetupId(const Base::Uuid &setupId)
		{
			m_setupId = setupId;
		}

		void SetScanDataAssetId(const Base::Uuid &assetId)
		{
			m_scanDataAssetId = assetId;
		}

		void SetScanType(ScanType scanType)
		{
			m_scanType = scanType;
		}

		void SetScannerSettings(const ScannerSettings &settings)
		{
			m_scannerSettings = settings;
		}

		void AddOrUpdatePointCloud(const PointCloud &pointCloud)
		{
			try
			{
				auto &existingPc = GetPointCloudByType(pointCloud.m_containerType);
				existingPc = pointCloud;
			}
			catch (const std::runtime_error &)
			{
				m_pointClouds.push_back(pointCloud);
			}
		}

		void SetPanorama(const Panorama &panorama)
		{
			m_panorama = panorama;
		}

		void AddRawImage(const RawImage &rawImage)
		{
			m_rawImages.push_back(rawImage);
		}

		Base::Uuid GetScanOrSetupOwnedRemoteId() const;

		static Ptr Load(const Base::Uuid &objectId);
		bool Load() override;
		bool LoadFromNode(const Node &node) override;
		LoadedObjects DeepLoad() override;
		bool Store() override;
		bool Remove() override;
		CloudObject::Ptr Clone() override
		{
			auto newScan = std::make_shared<CloudScan>();
			CloneInternal(newScan);
			return newScan;
		}

	protected:
		void CloneInternal(CloudObject::Ptr object) override
		{
			CloudObject::CloneInternal(object);
			auto newScan = std::static_pointer_cast<CloudScan>(object);
			newScan->m_setupId = m_setupId;
			newScan->m_scanDataAssetId = m_scanDataAssetId;
			newScan->m_scanType = m_scanType;
			newScan->m_scannerSettings = m_scannerSettings;
			newScan->m_pointClouds = m_pointClouds;
			newScan->m_panorama = m_panorama;
			newScan->m_rawImages = m_rawImages;
		}
	private:
		CloudScan(const CloudScan &) = delete;
		CloudScan &operator=(const CloudScan &) = delete;

		Base::Uuid m_setupId;
		Base::Uuid m_scanDataAssetId;

		ScanType m_scanType = ScanType::FullDome;
		ScannerSettings m_scannerSettings;
		std::vector<PointCloud> m_pointClouds;
		Panorama m_panorama;
		RawImages m_rawImages;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CLOUD_SCAN_H__

