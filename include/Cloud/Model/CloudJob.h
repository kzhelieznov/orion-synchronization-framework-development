//------------------------------------------------------------
// Name: CloudJob.h
//
// Description: Header for CloudJob class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_CLOUD_JOB_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CLOUD_JOB_H__

#include "Base/Logger.h"
#include "Base/Uuid.h"
#include "CloudObject.h"
#include "ControlPointData.h"
#include "Helpers/MathTypes.h"
#include "Helpers/String.h"
#include "ThumbnailProperties.h"

#include <memory>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Hexagon::Orion::Cloud::Model
{
	const ThumbnailProperties kNoThumbnail;

	struct JobProperties
	{
		std::string m_name;
		std::string m_description;
		std::string m_scannerSerialNumber;
		Base::Uuid m_folderId;
		ThumbnailProperties m_thumbnail;

		std::string m_locationAddress;
		Helpers::Math::Vector2d m_locationGeopoint;
		bool m_hasGeoreferencingData;
	};

	class CloudJob : public CloudObject
	{
		template <typename T>
		inline const T& GetRemoteJobProperty(const Base::Uuid &remoteJobId,
						     const T JobProperties::* member,
						     const T &defaultValue) const
		{
			try
			{
				const auto &properties = m_remoteJobProperties.at(remoteJobId);
				return properties.*member;
			}
			catch (const std::out_of_range &)
			{
				Base::Logger::Log(Base::LogLevel::Warning, "Remote job {} not found", remoteJobId.ToString());
				return defaultValue;
			}
		}

		template <typename T>
		inline void SetRemoteJobProperty(const Base::Uuid &remoteJobId,
						 T JobProperties::* member,
						 const T &value)
		{
			try
			{
				auto &properties = m_remoteJobProperties.at(remoteJobId);
				properties.*member = value;
			}
			catch (const std::out_of_range &)
			{
				Base::Logger::Log(Base::LogLevel::Warning, "Remote job {} not found", remoteJobId.ToString());
			}
		}
	public:
		using Ptr = std::shared_ptr<CloudJob>;
		using CPtr = std::shared_ptr<const CloudJob>;
		using RemoteJobs = std::unordered_set<Base::Uuid>;

		CloudJob();
		~CloudJob() override;

		const Base::Uuid &GetProjectId() const
		{
			return m_projectId;
		}

		const Base::Uuid &GetSceneRootId() const
		{
			return m_sceneRootId;
		}

		const Base::Uuid &GetProjectRootFolderId() const
		{
			return m_projectRootFolderId;
		}

		const Base::Uuid &GetAssetsFolderId(const Base::Uuid &remoteJobId) const
		{
			return GetRemoteJobProperty<Base::Uuid>(remoteJobId, &JobProperties::m_folderId, Base::Uuid::Null());
		}

		const ThumbnailProperties &GetThumbnail(const Base::Uuid &remoteJobId) const
		{
			return GetRemoteJobProperty<ThumbnailProperties>(remoteJobId, &JobProperties::m_thumbnail, kNoThumbnail);
		}

		const std::string &GetName() const
		{
			return CloudObject::GetName();
		}

		const std::string &GetName(const Base::Uuid &remoteJobId) const
		{
			return GetRemoteJobProperty<std::string>(remoteJobId, &JobProperties::m_name, Helpers::String::Empty());
		}

		const std::string &GetDescription(const Base::Uuid &remoteJobId) const
		{
			return GetRemoteJobProperty<std::string>(remoteJobId, &JobProperties::m_description, Helpers::String::Empty());
		}

		const std::string &GetScannerSerialNumber(const Base::Uuid &remoteJobId) const
		{
			return GetRemoteJobProperty<std::string>(remoteJobId, &JobProperties::m_scannerSerialNumber, Helpers::String::Empty());
		}

		const std::string &GetLocationAddress(const Base::Uuid &remoteJobId) const
		{
			return GetRemoteJobProperty<std::string>(remoteJobId, &JobProperties::m_locationAddress, Helpers::String::Empty());
		}

		const Helpers::Math::Vector2d &GetLocationGeopoint(const Base::Uuid &remoteJobId) const
		{
			const static Helpers::Math::Vector2d defaultValue = Helpers::Math::Vector2d{0.0};
			return GetRemoteJobProperty<Helpers::Math::Vector2d>(remoteJobId, &JobProperties::m_locationGeopoint, defaultValue);
		}

		bool HasGeoreferencingData(const Base::Uuid &remoteJobId) const
		{
			const static bool defaultValue = false;
			return GetRemoteJobProperty<bool>(remoteJobId, &JobProperties::m_hasGeoreferencingData, defaultValue);
		}

		const JobProperties &GetRemoteJobProperties(const Base::Uuid &remoteJobId) const
		{
			return m_remoteJobProperties.at(remoteJobId);
		}

		const RemoteJobs &GetRemoteJobIds() const
		{
			return m_remoteJobIds;
		}

		const std::vector<Base::Uuid> &GetSetupIds() const
		{
			return m_setupIds;
		}

		const std::vector<Base::Uuid> &GetBundleIds() const
		{
			return m_bundleIds;
		}

		const std::vector<Base::Uuid> &GetTagIds() const
		{
			return m_tagIds;
		}

		const std::vector<Base::Uuid> &GetTagCategoryIds() const
		{
			return m_tagCategoryIds;
		}

		const std::vector<Base::Uuid> &GetTagFieldLabelIds() const
		{
			return m_tagFieldLabelIds;
		}

		const Helpers::Math::Vector3d &GetOrigin() const
		{
			return m_origin;
		}

		std::vector<ControlPointData> &GetControlPoints()
		{
			return m_controlPoints;
		}

		const std::vector<ControlPointData> &GetControlPoints() const
		{
			return m_controlPoints;
		}

		void AssignRemoteJob(const Base::Uuid &remoteJobId, const std::string &scannerSerialNumber)
		{
			m_remoteJobIds.emplace(remoteJobId);
			m_remoteJobProperties[remoteJobId].m_scannerSerialNumber = scannerSerialNumber;
			SetRemoteId(CreateOwnerIdentifier(scannerSerialNumber, remoteJobId), remoteJobId);
		}

		void UnassignRemoteJob(const Base::Uuid &remoteJob)
		{
			m_remoteJobIds.erase(m_remoteJobIds.find(remoteJob));
			m_remoteJobProperties.erase(m_remoteJobProperties.find(remoteJob));
		}

		void SetAssetsFolder(const Base::Uuid &remoteJob, const Base::Uuid &folderId)
		{
			SetRemoteJobProperty<Base::Uuid>(remoteJob, &JobProperties::m_folderId, folderId);
		}

		void SetThumbnail(const Base::Uuid &remoteJob, const ThumbnailProperties &thumbnail)
		{
			SetRemoteJobProperty<ThumbnailProperties>(remoteJob, &JobProperties::m_thumbnail, thumbnail);
		}

		void SetName(const std::string &name)
		{
			CloudObject::SetName(name);
		}

		void SetName(const Base::Uuid &remoteJob, const std::string &name)
		{
			SetRemoteJobProperty<std::string>(remoteJob, &JobProperties::m_name, name);
		}

		void SetDescription(const Base::Uuid &remoteJob, const std::string &description)
		{
			SetRemoteJobProperty<std::string>(remoteJob, &JobProperties::m_description, description);
		}

		void SetProjectId(const Base::Uuid &projectId)
		{
			m_projectId = projectId;
		}

		void SetSceneRootId(const Base::Uuid &rootId)
		{
			m_sceneRootId = rootId;
		}

		void SetProjectRootFolderId(const Base::Uuid &folderId)
		{
			m_projectRootFolderId = folderId;
		}

		void AddBundle(const Base::Uuid &bundleId)
		{
			m_bundleIds.emplace_back(bundleId);
		}

		void RemoveBundle(const Base::Uuid &bundleId)
		{
			Erase(m_bundleIds, bundleId);
		}

		void ClearBundles()
		{
			m_bundleIds.clear();
		}

		void AddSetup(const Base::Uuid &setupId)
		{
			m_setupIds.emplace_back(setupId);
		}

		void RemoveSetup(const Base::Uuid &setupId)
		{
			Erase(m_setupIds, setupId);
		}

		void ClearSetups()
		{
			m_setupIds.clear();
		}

		void AddTag(const Base::Uuid &tagId)
		{
			m_tagIds.emplace_back(tagId);
		}

		void RemoveTag(const Base::Uuid &tagId)
		{
			Erase(m_tagIds, tagId);
		}

		void AddTagCategory(const Base::Uuid &tagCategoryId)
		{
			m_tagCategoryIds.emplace_back(tagCategoryId);
		}

		void RemoveTagCategory(const Base::Uuid &tagCategoryId)
		{
			Erase(m_tagCategoryIds, tagCategoryId);
		}

		void ClearTagCategories()
		{
			m_tagCategoryIds.clear();
		}

		void AddTagFieldLabel(const Base::Uuid &tagFieldLabelId)
		{
			m_tagFieldLabelIds.emplace_back(tagFieldLabelId);
		}

		void RemoveTagFieldLabel(const Base::Uuid &tagFieldLabelId)
		{
			Erase(m_tagFieldLabelIds, tagFieldLabelId);
		}

		void ClearTagFieldLabels()
		{
			m_tagFieldLabelIds.clear();
		}

		void SetOrigin(const Helpers::Math::Vector3d &origin)
		{
			m_origin = origin;
		}

		void AddControlPoint(const ControlPointData &controlPoint)
		{
			m_controlPoints.emplace_back(controlPoint);
		}

		void AddOrUpdateControlPoint(const ControlPointData &controlPoint)
		{
			const auto it = std::find_if(m_controlPoints.begin(), m_controlPoints.end(),
				[&controlPoint](const ControlPointData &cp) { return cp.m_id == controlPoint.m_id; });

			if (it != m_controlPoints.end())
			{
				*it = controlPoint;
			}
			else
			{
				m_controlPoints.push_back(controlPoint);
			}
		}

		void SetControlPointsRaw(std::vector<ControlPointData> &&controlPoints)
		{
			m_controlPoints = std::move(controlPoints);
		}

		void SetControlPoints(std::vector<ControlPointData> &&controlPoints)
		{
			std::unordered_set<Base::Uuid> newIds;
			for (const auto &controlPoint : controlPoints)
			{
				newIds.insert(controlPoint.m_id);
			}

			for (const auto &oldControlPoint : m_controlPoints)
			{
				if (!newIds.contains(oldControlPoint.m_id))
				{
					m_controlPointDeferredRemove.insert(oldControlPoint.m_id);
				}
			}

			for (const auto &newId : newIds)
			{
				m_controlPointDeferredRemove.erase(newId);
			}

			m_controlPoints = std::move(controlPoints);
		}

		void SetControlPoints(const std::vector<ControlPointData> &controlPoints)
		{
			std::vector<ControlPointData> controlPointsCopy = controlPoints;
			SetControlPoints(std::move(controlPointsCopy));
		}

		bool RemoveControlPoint(const Base::Uuid &id)
		{
			auto it = std::find_if(m_controlPoints.begin(), m_controlPoints.end(),
				[&id](const ControlPointData &controlPoint) { return controlPoint.m_id == id; });

			if (it == m_controlPoints.end())
			{
				return false;
			}

			m_controlPoints.erase(it);
			m_controlPointDeferredRemove.insert(id);

			return true;
		}

		void ClearControlPointDeferredRemovals()
		{
			m_controlPointDeferredRemove.clear();
		}

		const std::unordered_set<Base::Uuid> &GetControlPointDeferredRemove() const
		{
			return m_controlPointDeferredRemove;
		}

		void SetControlPointDeferredRemove(std::unordered_set<Base::Uuid> &&ids)
		{
			m_controlPointDeferredRemove = std::move(ids);
		}

		void SetScannerSerialNumber(const Base::Uuid &remoteJobId, const std::string &serialNumber)
		{
			SetRemoteJobProperty<std::string>(remoteJobId, &JobProperties::m_scannerSerialNumber, serialNumber);
		}

		void SetLocationAddress(const Base::Uuid &remoteJobId, const std::string &address)
		{
			SetRemoteJobProperty<std::string>(remoteJobId, &JobProperties::m_locationAddress, address);
		}

		void SetLocationGeopoint(const Base::Uuid &remoteJobId, const Helpers::Math::Vector2d &geopoint)
		{
			SetRemoteJobProperty<Helpers::Math::Vector2d>(remoteJobId, &JobProperties::m_locationGeopoint, geopoint);
		}

		void SetHasGeoreferencingData(const Base::Uuid &remoteJobId, bool hasGeoreferencingData)
		{
			SetRemoteJobProperty<bool>(remoteJobId, &JobProperties::m_hasGeoreferencingData, hasGeoreferencingData);
		}

		void SetRemoteJobProperties(const Base::Uuid &remoteJobId, const JobProperties &properties)
		{
			m_remoteJobIds.emplace(remoteJobId);
			m_remoteJobProperties[remoteJobId] = properties;
		}

		static std::string CreateOwnerIdentifier(const std::string serialNumber, const Base::Uuid &remoteId)
		{
			return serialNumber + "." + remoteId.ToString();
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
			auto newJob = std::make_shared<CloudJob>();
			CloneInternal(newJob);
			return newJob;
		}
	protected:
		void CloneInternal(CloudObject::Ptr object) override
		{
			CloudObject::CloneInternal(object);
			auto newJob = std::static_pointer_cast<CloudJob>(object);
			newJob->m_projectId = m_projectId;
			newJob->m_sceneRootId = m_sceneRootId;
			newJob->m_projectRootFolderId = m_projectRootFolderId;
			newJob->m_remoteJobIds = m_remoteJobIds;
			newJob->m_remoteJobProperties = m_remoteJobProperties;
			newJob->m_bundleIds = m_bundleIds;
			newJob->m_setupIds = m_setupIds;
			newJob->m_tagIds = m_tagIds;
			newJob->m_tagCategoryIds = m_tagCategoryIds;
			newJob->m_tagFieldLabelIds = m_tagFieldLabelIds;
			newJob->m_origin = m_origin;
			newJob->m_controlPoints = m_controlPoints;
			newJob->m_controlPointDeferredRemove = m_controlPointDeferredRemove;
		}
	private:
		CloudJob(const CloudJob &) = delete;
		CloudJob &operator=(const CloudJob &) = delete;

		Base::Uuid m_projectId;
		Base::Uuid m_sceneRootId;
		Base::Uuid m_projectRootFolderId;

		RemoteJobs m_remoteJobIds;
		std::unordered_map<Base::Uuid, JobProperties> m_remoteJobProperties;

		std::vector<ControlPointData> m_controlPoints;
		std::unordered_set<Base::Uuid> m_controlPointDeferredRemove;

		std::vector<Base::Uuid> m_bundleIds;
		std::vector<Base::Uuid> m_setupIds;
		std::vector<Base::Uuid> m_tagIds;
		std::vector<Base::Uuid> m_tagCategoryIds;
		std::vector<Base::Uuid> m_tagFieldLabelIds;

		Helpers::Math::Vector3d m_origin;

		// TODO: Add limit boxes
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CLOUD_JOB_H__
