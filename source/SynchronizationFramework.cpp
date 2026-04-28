//------------------------------------------------------------
// Name: SynchronizationFramework.h
//
// Description: SynchronizationFramework class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Configuration/ConfigurationManager.h"
#include "Cloud/GraphQLManager.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CacheManager.h"
#include "Cloud/SessionManager.h"
#include "Sync/SyncManager.h"
#include "SynchronizationFramework.h"


namespace Hexagon::Orion
{
	namespace
	{
		const std::string kOwner = "uat-hxdr";
	}

	struct SynchronizationFramework::Impl
	{
		Impl()
			: m_configurationManager(Configuration::ConfigurationManager::Create())
			, m_cloudModelCache(Cloud::Model::CacheManager::Create())
			, m_graphQLManager(Cloud::GraphQLManager::Create())
			, m_sessionManager(Cloud::SessionManager::Create())
			, m_syncManager(Sync::SyncManager::Create())
		{
			Base::Logger::SetLogger(std::make_unique<Base::StdOutLogger>());
		}
		
		~Impl()
		{
		}

		Configuration::ConfigurationManager &GetConfigurationManager()
		{
			assert(m_configurationManager);
			return *m_configurationManager.get();
		}
		Cloud::Model::CacheManager &GetCacheManager()
		{
			assert(m_cloudModelCache);
			return *m_cloudModelCache.get();
		}
		Cloud::IGraphQLManager &GetGraphQLManager()
		{
			assert(m_graphQLManager);
			return *m_graphQLManager.get();
		}
		Cloud::ISessionManager &GetSessionManager()
		{
			assert(m_sessionManager);
			return *m_sessionManager.get();
		}
		Sync::SyncManager &GetSyncManager()
		{
			assert(m_syncManager);
			return *m_syncManager.get();
		}

		void SetGraphQLManager(Cloud::IGraphQLManager::Ptr &&graphQLManager)
		{
			m_graphQLManager.swap(graphQLManager);
		}

		void SetSessionManager(Cloud::ISessionManager::Ptr &&sessionManager)
		{
			m_sessionManager.swap(sessionManager);
		}

		void OpenProject(const Base::Uuid &sceneId)
		{
			auto &configurationManager = GetConfigurationManager();
			if (configurationManager.GetCloudJob() != sceneId)
			{
				configurationManager.SetCloudJob(sceneId);
			}
			m_cloudModelCache->Load();
		}

		void AttachJobs(const std::vector<RemoteInfo> &remoteJobs)
		{
			if (m_configurationManager->GetCloudJob().IsNull())
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[SynchronizationFramework] No cloud job is set. Can't join to cloud project.");
				return;
			}
			if (m_syncManager->GetSyncState() != Sync::SyncState::NotStarted)
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[SynchronizationFramework] Synchronization is already configured and running. Skipping.");
				return;
			}
			if (!m_sessionManager->IsConnected())
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[SynchronizationFramework] Session manager is not connected. Can't join to cloud project.");
				return;
			}

			Cloud::Model::CloudJob::Ptr cloudJob = nullptr;
			if (auto job = m_cloudModelCache->LookUp(m_configurationManager->GetCloudJob()))
			{
				cloudJob = std::static_pointer_cast<Cloud::Model::CloudJob>(job);
			}

			if (!cloudJob)
			{
				cloudJob = std::static_pointer_cast<Cloud::Model::CloudJob>(Cloud::Model::CloudJob::Load(m_configurationManager->GetCloudJob()));
			}

			if (cloudJob)
			{
				for (const auto &remoteJob : remoteJobs)
				{
					cloudJob->AssignRemoteJob(remoteJob.remoteId, remoteJob.serialNumber);
				}
				// This is intended to not fail here, even if it fails job will be synchronized later
				cloudJob->Store();
				m_cloudModelCache->Store(cloudJob);
			}
			else
			{
				Base::Logger::Log(Base::LogLevel::Error, "[SynchronizationFramework] Cloud job not found in cache: {}", m_configurationManager->GetCloudJob().ToString());
			}
		}

		Base::Uuid CreateCollaborativeProject(const std::string &name)
		{
			return m_graphQLManager->CreateCollaborativeProject(name);
		}

	private:
		Configuration::ConfigurationManager::Ptr m_configurationManager;
		Cloud::Model::CacheManager::Ptr m_cloudModelCache;
		Cloud::IGraphQLManager::Ptr m_graphQLManager;
		Cloud::ISessionManager::Ptr m_sessionManager;
		Sync::SyncManager::Ptr m_syncManager;
	};
	
	SynchronizationFramework::~SynchronizationFramework() = default;
	SynchronizationFramework::SynchronizationFramework() : m_pImpl(std::make_unique<Impl>())
	{
	}
	
	SynchronizationFramework &SynchronizationFramework::GetInstance()
	{
		static SynchronizationFramework sf;
		return sf;
	}

	Configuration::ConfigurationManager &SynchronizationFramework::GetConfigurationManager()
	{
		return m_pImpl->GetConfigurationManager();
	}
	Cloud::Model::CacheManager &SynchronizationFramework::GetCacheManager()
	{
		return m_pImpl->GetCacheManager();
	}
	Cloud::IGraphQLManager &SynchronizationFramework::GetGraphQLManager()
	{
		return m_pImpl->GetGraphQLManager();
	}
	Cloud::ISessionManager &SynchronizationFramework::GetSessionManager()
	{
		return m_pImpl->GetSessionManager();
	}
	Sync::SyncManager &SynchronizationFramework::GetSyncManager()
	{
		return m_pImpl->GetSyncManager();
	}

	void SynchronizationFramework::OpenProject(const Base::Uuid &sceneId)
	{
		m_pImpl->OpenProject(sceneId);
	}

	void SynchronizationFramework::AttachJobs(const std::vector<RemoteInfo> &remoteJobs)
	{
		m_pImpl->AttachJobs(remoteJobs);
	}


	void SynchronizationFramework::SetGraphQLManager(Cloud::IGraphQLManager::Ptr &&graphQLManager)
	{
		m_pImpl->SetGraphQLManager(std::move(graphQLManager));
	}

	void SynchronizationFramework::SetSessionManager(Cloud::ISessionManager::Ptr &&sessionManager)
	{
		m_pImpl->SetSessionManager(std::move(sessionManager));
	}

	void SynchronizationFramework::SetLogger(Base::ILogger::Ptr &&logger)
	{
		Base::Logger::SetLogger(std::move(logger));
	}

	Base::Uuid SynchronizationFramework::CreateCollaborativeProject(const std::string &name)
	{
		return m_pImpl->CreateCollaborativeProject(name);
	}

	const std::string &SynchronizationFramework::GetOwner() const
	{
		return kOwner;
	}
}
