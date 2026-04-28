//------------------------------------------------------------
// Name: SyncThread.cpp
//
// Description: Implementation of SyncThread class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Cloud/GraphQLManager.h"
#include "Cloud/Model/CacheManager.h"
#include "Cloud/Model/Node.h"
#include "Configuration/ConfigurationManager.h"
#include "Sync/Strategy/BundleSyncStrategy.h"
#include "Sync/Strategy/JobSyncStrategy.h"
#include "Sync/Strategy/SetupSyncStrategy.h"
#include "Sync/Strategy/ScanSyncStrategy.h"
#include "Sync/Strategy/SyncStrategy.h"
#include "Sync/SyncThread.h"
#include "Sync/SyncTransaction.h"
#include "SynchronizationFramework.h"

#include <condition_variable>
#include <thread>
#include <unordered_set>

namespace Hexagon::Orion::Sync
{
	struct SyncThread::Impl
	{

		Impl()
		{

		}

		~Impl()
		{
			if (m_syncThread.joinable())
			{
				m_syncCv.notify_all();
				m_syncThread.join();
			}
		}

		void OnSourceConnected()
		{
			m_syncAll = true;
		}

		void OnSourceDisconnected()
		{

		}
		void OnDataModified()
		{
			// get object for sync (or specific data for sync)
			m_syncCv.notify_one();
		}

		void Start(SyncSettings::Ptr settings)
		{
			if (!m_isActive)
			{
				m_syncSettings = settings;
				auto &framework = SynchronizationFramework::GetInstance();

				m_isActive = true;
				if (m_syncThread.joinable())
				{
					m_syncThread.join();
				}
				m_syncThread = std::thread(&Impl::Run, this);
			}
		}

		void Stop()
		{
			m_isActive = false;
			m_syncCv.notify_one();
		}

		void UpdateObject(Cloud::Model::CloudObject::Ptr object)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &cloudModelCache = framework.GetCacheManager();
			assert(!object->GetLocalId().IsNull());
			object->SetHasLocalModifications(true);
			cloudModelCache.Store(object);
			/*if (object->GetId())
			{
				cloudModelCache.Store(object);
			}
			else
			{
				std::lock_guard lock(m_syncMutex);
				m_incomingLocalQueue.push_back(object);
			}*/
		}

		void Run() try
		{
			using namespace std::chrono_literals;
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sessionManager = framework.GetSessionManager();
			auto &cloudModelCache = framework.GetCacheManager();
			while (m_isActive)
			{
				/*if (!cloudModelCache.IsWarmedUp())
				{
					try
					{
						cloudModelCache.WarmUpCache();
						continue;
					}
					catch (const std::runtime_error &exception)
					{
						Base::Logger::Log(Base::LogLevel::Error, "[SyncThread] Failed to warm up cache: {}", exception.what());
					}
				}
				else*/
				{
					if (sessionManager.IsConnected())
					{
						m_syncState = SyncState::InProgress;
						Base::Logger::Log(Base::LogLevel::Debug, "[SyncThread] SYNC state is IN_PROGRESS");
						auto syncTransaction = SyncTransaction::Create();
						
						try
						{
							syncTransaction->Begin();
							{
								std::lock_guard lock(m_syncMutex);
								std::vector<Cloud::Model::CloudObject::Ptr> tmp;
								tmp.swap(m_incomingLocalQueue);
								//syncTransaction->SetLocalObjects(std::move(tmp));
							}

							syncTransaction->AddSyncStrategy(JobSyncStrategy::Create(syncTransaction->GetRootTransactionJob()));

							syncTransaction->Process(*m_syncSettings);

							syncTransaction->Commit();
							m_syncState = SyncState::Completed;
							Base::Logger::Log(Base::LogLevel::Debug, "[SyncThread] SYNC state is COMPLETED");
						}
						catch (const std::exception &e)
						{
							Base::Logger::Log(Base::LogLevel::Info, "[SyncThread] Synchronization error: {}", e.what());
							syncTransaction->Rollback();
							m_syncState = SyncState::Failure;
							Base::Logger::Log(Base::LogLevel::Debug, "[SyncThread] SYNC state is FAILURE");
						}
					}
					else
					{
						sessionManager.Reconnect();
					}
				}
				std::unique_lock lock(m_syncMutex);
				m_syncCv.wait_for(lock, m_isActive ? 60s : 1ns);
			}
			m_syncState = SyncState::NotStarted;
			Base::Logger::Log(Base::LogLevel::Debug, "[SyncThread] SYNC state is NOT_STARTED");
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "[SyncThread] Unhandled exception in sync thread: {}", e.what());
			m_syncState = SyncState::Failure;
		}

		SyncState GetSyncState() const
		{
			return m_syncState;
		}
	private:
		std::atomic_bool m_isActive = false;
		std::atomic_bool m_syncAll = true;
		std::atomic<SyncState> m_syncState = SyncState::NotStarted;
		std::mutex m_syncMutex;
		std::condition_variable m_syncCv;
		std::thread m_syncThread;
		std::vector<Cloud::Model::CloudObject::Ptr> m_incomingLocalQueue;
		SyncSettings::Ptr m_syncSettings;
	};

	SyncThread::SyncThread() : m_pImpl(std::make_unique<Impl>())
	{
	}

	SyncThread::~SyncThread() = default;

	SyncThread::Ptr SyncThread::Create()
	{
		return Ptr(new SyncThread());
	}

	void SyncThread::OnSourceConnected()
	{
		m_pImpl->OnSourceConnected();
	}
	void SyncThread::OnSourceDisconnected()
	{
		m_pImpl->OnSourceDisconnected();
	}
	void SyncThread::OnDataModified()
	{
		m_pImpl->OnDataModified();
	}

	void SyncThread::UpdateObject(Cloud::Model::CloudObject::Ptr object)
	{
		m_pImpl->UpdateObject(object);
	}

	void SyncThread::Start(SyncSettings::Ptr settings)
	{
		m_pImpl->Start(settings);
	}

	void SyncThread::Stop()
	{
		m_pImpl->Stop();
	}

	SyncState SyncThread::GetSyncState() const
	{
		return m_pImpl->GetSyncState();
	}
}
