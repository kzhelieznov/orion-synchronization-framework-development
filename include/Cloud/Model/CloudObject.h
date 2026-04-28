//------------------------------------------------------------
// Name: CloudObject.h
//
// Description: DataObject definition
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_CLOUD_OBJECT_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CLOUD_OBJECT_H__

#include "Base/Uuid.h"
#include "CacheManager.h"
#include "DataModel/DataTypes.h"
#include "Node.h"

#include <SynchronizationFramework.h>

#include <string>
#include <unordered_map>

namespace Hexagon::Orion::Cloud::Model
{

	struct FileRepresentation
	{
		size_t m_size = 0;
		Base::Uuid m_referencedAsset = Base::Uuid::Null();
		std::string m_uri = "";
		std::filesystem::path m_localFileReference = "";
		std::string m_checksum = "";
		bool m_visible = false;

		bool operator==(const FileRepresentation &other) const
		{
			return m_size == other.m_size &&
			       m_referencedAsset == other.m_referencedAsset &&
			       m_uri == other.m_uri &&
			       m_localFileReference == other.m_localFileReference &&
			       m_checksum == other.m_checksum &&
			       m_visible == other.m_visible;
		}
	};

	using Files = std::vector<FileRepresentation>;

	// FIXME: ...
	template<typename T>
	inline Base::Uuid GetModelId(const T &object)
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &cloudModelCache = framework.GetCacheManager();

		auto localId = cloudModelCache.GetLocalIdByRemoteId(object.GetId());
		if (!localId.IsNull())
		{
			return localId;
		}
		else
		{
			return object.GetId();
		}
	}

	template<>
	inline Base::Uuid GetModelId(const Base::Uuid &objectId)
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &cloudModelCache = framework.GetCacheManager();

		auto localId = cloudModelCache.GetLocalIdByRemoteId(objectId);
		if (!localId.IsNull())
		{
			return localId;
		}
		else
		{
			return objectId;
		}
	}

	template<typename Container, typename ContentType>
	void Erase(Container &container, ContentType &value)
	{
		if (container.empty())
		{
			return;
		}
		auto it = std::remove(container.begin(), container.end(), value);
		if (it == container.end()) // workaround for MacOS assertion
		{
			return;
		}
		container.erase(it, container.end());
	}

	class CloudObject : public std::enable_shared_from_this<CloudObject>
	{
	public:
		using Ptr = std::shared_ptr<CloudObject>;
		using CPtr = std::shared_ptr<const CloudObject>;
		using LoadedObjects = std::vector<Ptr>;
		CloudObject(DataModel::DataType type) : m_type(type)
		{
		}

		virtual ~CloudObject() = default;

		DataModel::DataType GetType() const
		{
			return m_type;
		}

		const Base::Uuid &GetId() const
		{
			return m_id;
		}

		const Base::Uuid &GetLocalId() const
		{
			return m_localId;
		}

		const Base::Uuid &GetOriginalId() const
		{
			return m_originalId;
		}

		const Base::Uuid &GetOwnedRemoteId() const
		{
			try
			{
				return m_remoteIds.at(m_owner);
			}
			catch (const std::out_of_range &)
			{
				return Base::Uuid::Null();
			}

		}

		const std::unordered_map<std::string, Base::Uuid> &GetRemoteIds() const
		{
			return m_remoteIds;
		}

		const Base::Uuid &GetRemoteId(const std::string &owner) const
		{
			try
			{
				return m_remoteIds.at(owner);
			}
			catch (const std::out_of_range &)
			{
				return Base::Uuid::Null();
			}
		}

		uint64_t GetModificationTime() const
		{
			return m_modificationTime;
		}

		uint64_t GetCascadeModificationTime() const
		{
			return m_cascadeModificationTime.value_or(m_modificationTime);
		}

		const std::string &GetName() const
		{
			return m_name;
		}

		const std::string &GetDescription() const
		{
			return m_description;
		}

		const std::string &GetOwner() const
		{
			return m_owner;
		}

		bool IsVisible() const
		{
			return m_isVisible;
		}

		bool IsFullyLoaded() const
		{
			return m_fullyLoaded;
		}

		bool IsDeleted() const
		{
			return m_isDeleted;
		}

		bool HasLocalModifications() const
		{
			return m_hasLocalModifications;
		}

		int GetCustomMetadataVersion() const
		{
			return m_customMetadataVersion;
		}

		const Base::Uuid &GetCustomMetadataId() const
		{
			return m_customMetadataId;
		}

		void SetId(const Base::Uuid &cloudId)
		{
			m_id = cloudId;
		}

		void SetLocalId(const Base::Uuid &localId)
		{
			m_localId = localId;
		}

		void SetOriginalId(const Base::Uuid &originalId)
		{
			m_originalId = originalId;
		}

		void SetRemoteId(const std::string &owner, const Base::Uuid &remoteId)
		{
			m_remoteIds[owner] = remoteId;
		}

		void SetRemoteIds(std::unordered_map<std::string, Base::Uuid> &&remoteIds)
		{
			m_remoteIds = std::move(remoteIds);
		}

		void SetModificationTime(uint64_t modificationTime)
		{
			m_modificationTime = modificationTime;
		}

		void SetCascadeModificationTime(uint64_t cascadeModificationTime)
		{
			m_cascadeModificationTime = cascadeModificationTime;
		}

		void SetName(const std::string &name)
		{
			m_name = name;
		}

		void SetDescription(const std::string &description)
		{
			m_description = description;
		}

		void SetVisible(bool isVisible)
		{
			m_isVisible = true;
		}

		void SetCustomMetadataVersion(int version)
		{
			m_customMetadataVersion = version;
		}

		void SetCustomMetadataId(const Base::Uuid &customMetadataId)
		{
			m_customMetadataId = customMetadataId;
		}

		void SetDeleted(bool isDeleted)
		{
			m_isDeleted = isDeleted;
		}

		void SetOwner(const std::string &owner)
		{
			m_owner = owner;
		}

		void SetHasLocalModifications(bool hasLocalModifications)
		{
			m_hasLocalModifications = hasLocalModifications;
		}

		virtual bool Load() = 0;
		virtual bool LoadFromNode(const Node &node) = 0;
		virtual LoadedObjects DeepLoad() = 0;
		virtual bool Store() = 0;
		virtual bool Remove() = 0;
		virtual CloudObject::Ptr Clone() = 0;
	protected:
		void OnLoad()
		{
			m_fullyLoaded = true;
		}
		virtual void CloneInternal(CloudObject::Ptr object)
		{
			object->m_type = m_type;
			object->m_id = m_id;
			object->m_localId = m_localId;
			object->m_originalId = m_originalId;
			object->m_remoteIds = m_remoteIds;
			object->m_modificationTime = m_modificationTime;
			object->m_cascadeModificationTime = m_cascadeModificationTime;
			object->m_name = m_name;
			object->m_description = m_description;
			object->m_owner = m_owner;
			object->m_hasLocalModifications = m_hasLocalModifications;
			object->m_isVisible = m_isVisible;
			object->m_fullyLoaded = m_fullyLoaded;
			object->m_customMetadataVersion = m_customMetadataVersion;
			object->m_customMetadataId = m_customMetadataId;
			object->m_isDeleted = m_isDeleted;
			object->m_hasLocalModifications = m_hasLocalModifications;
		}
	private:
		CloudObject(const CloudObject &) = delete;
		CloudObject &operator=(const CloudObject &) = delete;

		DataModel::DataType m_type;
		Base::Uuid m_id;
		Base::Uuid m_localId;
		Base::Uuid m_originalId;
		std::unordered_map<std::string, Base::Uuid> m_remoteIds;
		uint64_t m_modificationTime;
		std::optional<uint64_t> m_cascadeModificationTime;
		std::string m_name;
		std::string m_description;
		std::string m_owner;
		int m_customMetadataVersion = -1;
		Base::Uuid m_customMetadataId;
		bool m_hasLocalModifications = false;
		bool m_isVisible;
		bool m_fullyLoaded = false;
		bool m_isDeleted = false;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CLOUD_OBJECT_H__
