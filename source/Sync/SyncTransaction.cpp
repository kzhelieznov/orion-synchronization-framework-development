//------------------------------------------------------------
// Name: SyncTransaction.cpp
//
// Description: SyncTransaction class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/CloudObject.h"
#include "Sync/Strategy/JobSyncStrategy.h"
#include "Sync/Strategy/SetupSyncStrategy.h"
#include "Sync/Strategy/ScanSyncStrategy.h"
#include "Sync/SyncCloudTransaction.h"
#include "Sync/SyncManager.h"
#include "Sync/Strategy/SyncStrategy.h"
#include "Sync/SyncSettings.h"
#include "Sync/SyncTransaction.h"
#include "Sync/TransactionObject/TransactionObject.h"
#include "Sync/TransactionObjectTree.h"
#include "SynchronizationFramework.h"

#include <memory>
#include <vector>

namespace Hexagon::Orion::Sync
{
	struct SyncTransaction::Impl
	{
		Impl(SyncTransaction &outher)
			: m_outer(outher)
			, m_cloudTransaction(SyncCloudTransaction::Create())
		{

		}

		void AddObjectsToCloudTransaction(Cloud::Model::CloudObject::Ptr object)
		{
			m_cloudTransaction->AddObjectsToCloudTransaction(object);
		}

		void UpdateObjectInTransaction(Cloud::Model::CloudObject::Ptr object)
		{
			m_cloudTransaction->UpdateObjectInTransaction(object);
		}

		void Begin()
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &cache = framework.GetCacheManager();
			cache.Lock();
			try
			{
				m_cloudTransaction->Begin();

				m_transactionObjectTree = TransactionObjectTree::Create(m_outer);
			}
			catch (const std::exception &e)
			{
				cache.Unlock();
				throw e;
			}
		}

		void Process(const SyncSettings &settings)
		{
			while (!m_syncStrategiesQueue.empty())
			{
				const auto syncStrategy = m_syncStrategiesQueue.front(); 
				m_syncStrategiesQueue.pop();

				syncStrategy->Sync(m_outer, settings);
			}
		}

		void Commit()
		{
			// TODO: set default scene version on cloud
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();
			auto &cache = framework.GetCacheManager();
			auto &syncManager = framework.GetSyncManager();

			m_transactionObjectTree->ProcessObjectActions(m_outer);

			m_cloudTransaction->Commit();

			for (auto task : m_uploadTasks)
			{
				syncManager.AddUploadTask(task);
			}
			for (auto task : m_downloadTasks)
			{
				syncManager.AddDownloadTask(task);
			}
			cache.Unlock(true);
			// TODO: notify objects if there is real data change
			//if (!m_transactionCache.empty())
			{
				syncManager.NewData.NotifyHandlers();
			}
		}

		void Rollback()
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();
			auto &cache = framework.GetCacheManager();

			m_downloadTasks.clear();
			m_uploadTasks.clear();
			cache.Unlock();
			m_cloudTransaction->Rollback();
		}

		void AddSyncStrategy(SyncStrategy::Ptr syncStrategy) 
		{
			m_syncStrategiesQueue.push(syncStrategy);
		}

		void AddDownloadTask(SyncTask::Ptr task)
		{
			m_downloadTasks.emplace_back(task);
		}
		void AddUploadTask(SyncTask::Ptr task)
		{
			m_uploadTasks.emplace_back(task);
		}

		TransactionJob::Ptr GetRootTransactionJob() const
		{
			if (!m_transactionObjectTree) 
			{
				return nullptr;
			}

			return m_transactionObjectTree->GetRootTransactionJob();
		}

		TransactionObject::Ptr GetTransactionObjectByAnyId(const Base::Uuid &objectId) const
		{
			return m_transactionObjectTree->GetTransactionObjectByAnyId(objectId);
		}

		TransactionBundle::Ptr CreateNewTransactionBundle(TransactionJob::Ptr transactionParentJob)
		{
			return m_transactionObjectTree->CreateNewTransactionBundle(m_outer, transactionParentJob);
		}

	private:
		SyncTransaction &m_outer;
		SyncCloudTransaction::Ptr m_cloudTransaction;
		TransactionObjectTree::Ptr m_transactionObjectTree;
		std::vector<SyncTask::Ptr> m_downloadTasks;
		std::vector<SyncTask::Ptr> m_uploadTasks;
		std::queue<SyncStrategy::Ptr> m_syncStrategiesQueue;
	};

	SyncTransaction::SyncTransaction() : m_pImpl(std::make_unique<Impl>(*this))
	{
	}

	SyncTransaction::~SyncTransaction() = default;

	SyncTransaction::Ptr SyncTransaction::Create()
	{
		return Ptr(new SyncTransaction());
	}

	void SyncTransaction::Begin()
	{
		m_pImpl->Begin();
	}

	void SyncTransaction::Process(SyncSettings &syncSettings)
	{
		m_pImpl->Process(syncSettings);
	}

	void SyncTransaction::Commit()
	{
		m_pImpl->Commit();
	}

	void SyncTransaction::Rollback()
	{
		m_pImpl->Rollback();
	}

	void SyncTransaction::AddDownloadTask(SyncTask::Ptr task)
	{
		m_pImpl->AddDownloadTask(task);
	}
	void SyncTransaction::AddUploadTask(SyncTask::Ptr task)
	{
		m_pImpl->AddUploadTask(task);
	}

	void SyncTransaction::AddObjectsToCloudTransaction(Cloud::Model::CloudObject::Ptr object)
	{
		m_pImpl->AddObjectsToCloudTransaction(object);
	}

	void SyncTransaction::UpdateObjectInTransaction(Cloud::Model::CloudObject::Ptr object)
	{
		m_pImpl->UpdateObjectInTransaction(object);
	}

	void SyncTransaction::AddSyncStrategy(SyncStrategy::Ptr syncStrategy) 
	{
		m_pImpl->AddSyncStrategy(syncStrategy);
	}

	TransactionJob::Ptr SyncTransaction::GetRootTransactionJob() const
	{
		return m_pImpl->GetRootTransactionJob();
	}

	TransactionObject::Ptr SyncTransaction::GetTransactionObjectByAnyId(const Base::Uuid &objectId) const
	{
		return m_pImpl->GetTransactionObjectByAnyId(objectId);
	}

	TransactionBundle::Ptr SyncTransaction::CreateNewTransactionBundle(TransactionJob::Ptr transactionParentJob)
	{
		return m_pImpl->CreateNewTransactionBundle(transactionParentJob);
	}
}
