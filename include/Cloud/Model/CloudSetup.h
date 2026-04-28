//------------------------------------------------------------
// Name: CloudSetup.h
//
// Description: Header for CloudSetup class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_CLOUD_SETUP_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CLOUD_SETUP_H__

#include "Base/Uuid.h"
#include "Helpers/MathTypes.h"

#include "CloudObject.h"
#include "TargetData.h"
#include "ThumbnailProperties.h"

#include <memory>
#include <unordered_map>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudSetup : public CloudObject
	{
	public:
		struct SensorInfo
		{
			std::string m_scannerType;
			std::string m_serialNumber;
			std::string m_hardwareVersion;
			std::string m_firmwareVersion;
			std::string m_publishingApplication;
			std::string m_publishingApplicationVersion;
		};

		struct GnssData
		{
			double m_latitude;
			double m_longitude;
			double m_altitude;
			double m_hdop;
			std::string m_gGAMessage;
		};

		struct CompassData
		{
			double m_angle;
			int m_accuracy;
		};

		struct SensorData
		{
			CompassData m_compassData;
			GnssData m_gnssData;
		};

		struct VisData
		{
			Helpers::Math::Matrix4d m_deltaPose;
			Base::Uuid m_sourceSetup; // remote id?
		};

		using Ptr = std::shared_ptr<CloudSetup>;
		using CPtr = std::shared_ptr<const CloudSetup>;
		CloudSetup();

		const Base::Uuid &GetParentJobId() const
		{
			return m_jobId;
		}

		const Base::Uuid &GetParentBundleId() const
		{
			return m_bundleId;
		}

		const Base::Uuid &GetAssetFolderId() const
		{
			return m_assetFolderId;
		}

		const std::vector<Base::Uuid> &GetTagIds() const
		{
			return m_tagIds;
		}

		const std::vector<Base::Uuid> &GetScanIds() const
		{
			return m_scanIds;
		}

		std::unordered_map<Base::Uuid, TargetData> &GetTargets() noexcept
		{
			return m_targets;
		}

		const std::unordered_map<Base::Uuid, TargetData> &GetTargets() const noexcept
		{
			return m_targets;
		}

		const Helpers::Math::Vector3d &GetPosition() const
		{
			return m_position;
		}

		const Helpers::Math::Vector3d &GetRotation() const
		{
			return m_rotation;
		}

		const Helpers::Math::Vector3d &GetScale() const
		{
			return m_scale;
		}

		const SensorInfo &GetSensorInfo() const
		{
			return m_sensorInfo;
		}

		const VisData &GetVisData() const
		{
			return m_visData;
		}

		const Base::Uuid &GetKnownPoint() const
		{
			return m_knownPoint;
		}

		const ThumbnailProperties &GetThumbnailProperties() const
		{
			return m_thumbnailProperties;
		}

		bool IsFixed() const
		{
			return m_isFixed;
		}

		double GetInstrumentHeight() const
		{
			return m_instrumentHeight;
		}

		const SensorData &GetSensorData() const
		{
			return m_sensorData;
		}

		void SetAssetFolderId(const Base::Uuid &assetFolderId)
		{
			m_assetFolderId = assetFolderId;
		}

		void SetParentJobId(const Base::Uuid &jobId)
		{
			m_jobId = jobId;
		}

		void SetParentBundleId(const Base::Uuid &bundleId)
		{
			m_bundleId = bundleId;
		}

		void AddTag(const Base::Uuid &tagId)
		{
			m_tagIds.emplace_back(tagId);
		}

		void SetTagIds(std::vector<Base::Uuid> &&tagIds)
		{
			m_tagIds = std::move(tagIds);
		}

		void RemoveTag(const Base::Uuid &tagId)
		{
			Erase(m_tagIds, tagId);
		}

		void AddScan(const Base::Uuid &scanId)
		{
			m_scanIds.emplace_back(scanId);
		}

		void SetScanIds(std::vector<Base::Uuid> &&scanIds)
		{
			m_scanIds = std::move(scanIds);
		}

		void RemoveScan(const Base::Uuid &scanId)
		{
			Erase(m_scanIds, scanId);
		}

		void ClearScans()
		{
			m_scanIds.clear();
		}

		void SetTargets(std::unordered_map<Base::Uuid, TargetData> &&targets) noexcept
		{
			m_targets = std::move(targets);
		}

		void SetTargets(const std::unordered_map<Base::Uuid, TargetData> &targets)
		{
			m_targets = targets;
		}

		void AddOrUpdateTarget(const Base::Uuid &targetId, TargetData &&target)
		{
			m_targets.insert_or_assign(targetId, std::move(target));
		}

		void RemoveTarget(const Base::Uuid &targetId)
		{
			m_targets.erase(targetId);
		}

		void SetPosition(const Helpers::Math::Vector3d &position)
		{
			m_position = position;
		}

		void SetRotation(const Helpers::Math::Vector3d &rotation)
		{
			m_rotation = rotation;
		}

		void SetScale(const Helpers::Math::Vector3d &scale)
		{
			m_scale = scale;
		}

		void SetSensorInfo(const SensorInfo &sensorInfo)
		{
			m_sensorInfo = sensorInfo;
		}

		void SetVisData(const VisData &visData)
		{
			m_visData = visData;
		}

		void SetKnownPoint(const Base::Uuid &knownPoint)
		{
			m_knownPoint = knownPoint;
		}

		void SetFixed(bool isFixed)
		{
			m_isFixed = isFixed;
		}

		void SetInstrumentHeight(double instrumentHeight)
		{
			m_instrumentHeight = instrumentHeight;
		}

		void SetSensorData(const SensorData &sensorData)
		{
			m_sensorData = sensorData;
		}

		void SetThumbnailProperties(const ThumbnailProperties &thumbnailProperties)
		{
			m_thumbnailProperties = thumbnailProperties;
		}

		static Ptr Load(const Base::Uuid &objectId);
		static LoadedObjects DeepLoad(const Base::Uuid &objectId);
		bool Load() override;
		bool LoadFromNode(const Node &node) override;
		LoadedObjects DeepLoad() override;
		bool Store() override;
		bool Remove() override;
		CloudObject::Ptr Clone() override
		{
			auto newSetup = std::make_shared<CloudSetup>();
			CloneInternal(newSetup);
			return newSetup;
		}

	protected:
		void CloneInternal(CloudObject::Ptr object) override
		{
			CloudObject::CloneInternal(object);
			auto newSetup = std::static_pointer_cast<CloudSetup>(object);
			newSetup->m_jobId = m_jobId;
			newSetup->m_bundleId = m_bundleId;
			newSetup->m_assetFolderId = m_assetFolderId;
			newSetup->m_tagIds = m_tagIds;
			newSetup->m_scanIds = m_scanIds;
			newSetup->m_targets = m_targets;
			newSetup->m_position = m_position;
			newSetup->m_rotation = m_rotation;
			newSetup->m_scale = m_scale;
			newSetup->m_sensorInfo = m_sensorInfo;
			newSetup->m_visData = m_visData;
			newSetup->m_sensorData = m_sensorData;
			newSetup->m_knownPoint = m_knownPoint;
			newSetup->m_isFixed = m_isFixed;
			newSetup->m_instrumentHeight = m_instrumentHeight;
			newSetup->m_thumbnailProperties = m_thumbnailProperties;
		}
	private:
		CloudSetup(const CloudSetup &) = delete;
		CloudSetup &operator=(const CloudSetup &) = delete;

		Base::Uuid m_jobId;
		Base::Uuid m_bundleId;
		Base::Uuid m_assetFolderId;

		std::vector<Base::Uuid> m_tagIds;
		std::vector<Base::Uuid> m_scanIds;

		std::unordered_map<Base::Uuid, TargetData> m_targets;

		Helpers::Math::Vector3d m_position;
		Helpers::Math::Vector3d m_rotation;
		Helpers::Math::Vector3d m_scale;

		SensorInfo m_sensorInfo;
		VisData m_visData;
		SensorData m_sensorData;
		Base::Uuid m_knownPoint;
		ThumbnailProperties m_thumbnailProperties;
		bool m_isFixed;
		double m_instrumentHeight;

		// TODO: Add thumbnail support
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CLOUD_SETUP_H__
