//------------------------------------------------------------
// Name: CacheStorage.cpp
//
// Description: CacheStorage class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/CacheStorage.h"
#include "Cloud/Model/CacheSnapshot.h"
#include "Cloud/Model/CloudBundle.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudSetup.h"
#include "Cloud/Model/CloudScan.h"
#include "Cloud/Model/Persistence/ObjectIndexDeserializer.h"
#include "Cloud/Model/Persistence/ObjectIndexSerializer.h"
#include "Configuration/ConfigurationManager.h"
#include <memory>
#include <ranges>

namespace Hexagon::Orion::Cloud::Model
{
	namespace
	{
		constexpr auto kIndexFile = "index.json";
	}

	struct CacheStorage::Impl
	{
		Impl()
		{
		}

		CloudObject::Ptr LookUp(const Base::Uuid &objectId) const
		{
			auto it = m_objectsCache.find(objectId);
			if (it != m_objectsCache.cend())
			{
				return it->second->Clone();
			}
			return nullptr;
		}

		CloudObject::Ptr LookUpByRemoteId(const Base::Uuid &objectId) const
		{
			CloudObject::Ptr result = nullptr;
			auto idIt = m_remoteToLocalMap.find(objectId);
			if (idIt != m_remoteToLocalMap.cend())
			{
				auto objectIt = m_objectsCache.find(idIt->second);
				if (objectIt != m_objectsCache.cend())
				{
					result = objectIt->second->Clone();
				}
			}
			return result;
		}

		void Clear()
		{
			m_objectsCache.clear();
			m_remoteToLocalMap.clear();
		}

		void Store(CloudObject::Ptr object)
		{
			m_objectsCache[object->GetLocalId()] = object;
			if (!object->GetId().IsNull())
			{
				m_remoteToLocalMap[object->GetId()] = object->GetLocalId();
			}
			if (!object->GetOriginalId().IsNull())
			{
				m_remoteToLocalMap[object->GetOriginalId()] = object->GetLocalId();
			}
			for (const auto &[owner, remoteId] : object->GetRemoteIds())
			{
				if (!remoteId.IsNull())
				{
					m_remoteToLocalMap[remoteId] = object->GetLocalId();
				}
			}
		}

		void Erase(const Base::Uuid &objectId)
		{
			auto it = m_objectsCache.find(objectId);
			if (it != m_objectsCache.cend())
			{
				auto object = it->second;
				m_objectsCache.erase(it);
				if (!object->GetId().IsNull())
				{
					m_remoteToLocalMap.erase(object->GetId());
				}
				if (!object->GetOriginalId().IsNull())
				{
					m_remoteToLocalMap.erase(object->GetOriginalId());
				}
				for (const auto &[owner, remoteId] : object->GetRemoteIds())
				{
					if (!remoteId.IsNull())
					{
						m_remoteToLocalMap.erase(remoteId);
					}
				}
			}
		}

		Base::Uuid GetLocalIdByRemoteId(const Base::Uuid &remoteId) const
		{
			auto it = m_remoteToLocalMap.find(remoteId);
			if (it != m_remoteToLocalMap.cend())
			{
				return it->second;
			}
			return Base::Uuid::Null();
		}

		inline std::filesystem::path GetIndexPath(const Base::Uuid &cloudJobId) const
		{
			if (cloudJobId.IsNull())
			{
				Base::Logger::Log(Base::LogLevel::Error, "[CacheManager] Can't get CacheManager index path: Cloud job ID is null");
				throw std::runtime_error("Can't get CacheManager index path: Cloud job ID is null");
			}
			auto &framework = SynchronizationFramework::GetInstance();
			auto &configurationManager = framework.GetConfigurationManager();
			return configurationManager.GetPersistentStoragePath()/ cloudJobId.ToString()/ kIndexFile;

		}

		inline std::filesystem::path GetIndexPath() const
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &configurationManager = framework.GetConfigurationManager();
			return GetIndexPath(configurationManager.GetCloudJob());
		}

		void Dump()
		{
			const std::filesystem::path indexFilePath = GetIndexPath();
			Model::Persistence::ObjectIndexSerializer::Ptr serializer = Model::Persistence::ObjectIndexSerializer::Create();
			if (!serializer->Serialize(m_objectsCache, indexFilePath))
			{
				Base::Logger::Log(Base::LogLevel::Error, "[CacheManager] Failed to dump CacheManager");
				throw std::runtime_error("Failed to dump CacheManager");
			}
		}

		void Load()
		{
			const std::filesystem::path indexFilePath = GetIndexPath();

			if (!std::filesystem::exists(indexFilePath) || !std::filesystem::is_regular_file(indexFilePath))
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[CacheManager] Index file does not exist or is not a regular file: {}", indexFilePath.string());
				return;
			}

			Model::Persistence::ObjectIndexDeserializer::Ptr deserializer = Model::Persistence::ObjectIndexDeserializer::Create();

			Base::Logger::Log(Base::LogLevel::Info, "[CacheManager] Loading index file: {}", indexFilePath.string());

			std::unordered_map<Base::Uuid, Model::CloudObject::Ptr> tempCache;
			std::unordered_map<Base::Uuid, Base::Uuid> tempRemoteToLocalMap;
			if (!deserializer->Deserialize(indexFilePath, tempCache))
			{
				Base::Logger::Log(Base::LogLevel::Error, "[CacheManager] Failed to load index file: {}", indexFilePath.string());
				m_remoteToLocalMap.clear();
				m_objectsCache.clear();
				throw std::runtime_error("Failed to load CacheManager index file: " + indexFilePath.string());
			}

			// Merge loaded objects into the main cache
			for (auto &[uuid, object] : tempCache)
			{
				if (!object->GetId().IsNull())
				{
					tempRemoteToLocalMap[object->GetId()] = object->GetLocalId();
				}
				if (!object->GetOriginalId().IsNull())
				{
					tempRemoteToLocalMap[object->GetOriginalId()] = object->GetLocalId();
				}
				for (const auto &[owner, remoteId] : object->GetRemoteIds())
				{
					if (!remoteId.IsNull())
					{
						tempRemoteToLocalMap[remoteId] = object->GetLocalId();
					}
				}
			}

			m_objectsCache.swap(tempCache);
			m_remoteToLocalMap.swap(tempRemoteToLocalMap);
			Base::Logger::Log(Base::LogLevel::Info, "[CacheManager] Loaded {} objects from persistent storage", m_objectsCache.size());
		}

		CacheSnapshot::Ptr CreateSnapshot() const
		{
			return CacheSnapshot::Create(Clone());
		}

		CacheStorage::Ptr Clone() const
		{
			auto selfCopy = Ptr(new CacheStorage);
			for (const auto &[id, object] : m_objectsCache)
			{
				selfCopy->m_pImpl->m_objectsCache.emplace(id, object->Clone());
			}
			selfCopy->m_pImpl->m_remoteToLocalMap = m_remoteToLocalMap;
			return selfCopy;
		}

	private:
		std::unordered_map<Base::Uuid, Model::CloudObject::Ptr> m_objectsCache;
		std::unordered_map<Base::Uuid, Base::Uuid> m_remoteToLocalMap;
	};

	CacheStorage::CacheStorage()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	CacheStorage::~CacheStorage() = default;

	CacheStorage::Ptr CacheStorage::Create()
	{
		return std::make_shared<CacheStorage>();
	}

	std::shared_ptr<CloudObject> CacheStorage::LookUp(const Base::Uuid &objectId) const
	{
		return m_pImpl->LookUp(objectId);
	}

	std::shared_ptr<CloudObject> CacheStorage::LookUpByRemoteId(const Base::Uuid &remoteId) const
	{
		return m_pImpl->LookUpByRemoteId(remoteId);
	}

	Base::Uuid CacheStorage::GetLocalIdByRemoteId(const Base::Uuid &remoteId) const
	{
		return m_pImpl->GetLocalIdByRemoteId(remoteId);
	}

	void CacheStorage::Store(std::shared_ptr<CloudObject> object)
	{
		m_pImpl->Store(object);
	}

	void CacheStorage::Erase(const Base::Uuid &objectId)
	{
		m_pImpl->Erase(objectId);
	}

	void CacheStorage::Clear()
	{
		m_pImpl->Clear();
	}

	void CacheStorage::Dump() const
	{
		m_pImpl->Dump();
	}

	void CacheStorage::Load()
	{
		m_pImpl->Load();
	}

	CacheSnapshot::Ptr CacheStorage::CreateSnapshot() const
	{
		return m_pImpl->CreateSnapshot();
	}
}
