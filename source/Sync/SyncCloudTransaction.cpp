//------------------------------------------------------------
// Name: SyncCloudTransaction.cpp
//
// Description: Implementation for SyncCloudTransaction class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Sync/SyncCloudTransaction.h"

#include "Base/Logger.h"
#include "Configuration/ConfigurationManager.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CustomMetadataNode.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/LockNode.h"
#include "Cloud/Model/Node.h"
#include "Cloud/Model/ResultNode.h"
#include "DataModel/DataTypes.h"
#include "SynchronizationFramework.h"

#include <unordered_set>

namespace Hexagon::Orion::Sync
{
	struct SyncCloudTransaction::Impl
	{
		// TODO: Support for multiple objects at once
		void AddObjectsToCloudTransaction(Cloud::Model::CloudObject::Ptr object)
		{
			Base::Logger::Log(Base::LogLevel::Debug, "[SyncCloudTransaction] Trying to add object to cloud transaction: {} ({})", object->GetOriginalId().ToString(), object->GetName());
			if (object->GetId().IsNull() || object->GetOriginalId().IsNull())
			{
				Base::Logger::Log(Base::LogLevel::Debug, "[SyncCloudTransaction] Object not created in cloud, it will inherit parent transaction");
				return;
			}
			if (m_objectsInTransaction.find(object->GetOriginalId()) != m_objectsInTransaction.cend())
			{
				Base::Logger::Log(Base::LogLevel::Debug, "[SyncCloudTransaction] Object already in cloud transaction");
				return;
			}
			auto &framework = SynchronizationFramework::GetInstance();
			auto &cacheManager = framework.GetCacheManager();
			// Store object in cache to avoid loading new object when update ID logic is called
			cacheManager.Store(object);
			// FIXME: Rework the CloudJob object to match other objects GetId() should return the node ID, not the scene ID
			// and persistent scene ID should be stored in another member variable. Job still should be loaded by persistent scene ID.
			if (object->GetType() == DataModel::DataType::Job)
			{
				auto jobObject = std::static_pointer_cast<Cloud::Model::CloudJob>(object);
				AddObjectsToCloudTransaction(jobObject->GetSceneRootId());
			}
			else
			{
				AddObjectsToCloudTransaction(object->GetId());
			}
		}

		void AddObjectsToCloudTransaction(const Base::Uuid &objectId)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &configurationManager = framework.GetConfigurationManager();
			auto &graphQLManager = framework.GetGraphQLManager();
			Cloud::Model::Node::Ptr transactionTree = nullptr;
			if (m_transactionId.IsNull())
			{
				transactionTree = graphQLManager.StartTransaction("SyncTransaction", {{ objectId }});
			}
			else
			{
				transactionTree = graphQLManager.AddToSceneLock(m_transactionId, {{ objectId }});
			}
			if (transactionTree && transactionTree->GetType() != Cloud::Model::NodeType::LocksContainer)
			{
				if (transactionTree->GetType() == Cloud::Model::NodeType::Error)
				{
					const auto &errorNode = static_cast<const Cloud::Model::ErrorNode &>(*transactionTree.get());
					Base::Logger::Log(Base::LogLevel::Error, "[SyncCloudTransaction] Can't add object to cloud transaction: {}",
							  errorNode.GetMessage());
				}
				else
				{
					Base::Logger::Log(Base::LogLevel::Error, "[SyncCloudTransaction] Can't start cloud transaction");
				}
				throw std::runtime_error("Can't start cloud transaction");
			}

			const auto &children = transactionTree->GetChildren();
			if (children.size() != 1)
			{
				Base::Logger::Log(Base::LogLevel::Error, "[SyncCloudTransaction] Malformed transaction data: invalid tree structure");
				throw std::runtime_error("Malformed transaction data");
			}
			if (!children[0] || children[0]->GetType() != Cloud::Model::NodeType::SceneLock)
			{
				Base::Logger::Log(Base::LogLevel::Error, "[SyncCloudTransaction] Malformed transaction data: invalid node type");
				throw std::runtime_error("Malformed transaction data: invalid node type");
			}
			m_transactionId = children[0]->GetId();
			UpdateObjects(static_cast<const Cloud::Model::LockNode &>(*children[0].get()));
		}

		void UpdateObjectInTransaction(Cloud::Model::CloudObject::Ptr object)
		{
			if (object->GetId().IsNull() || object->GetOriginalId().IsNull())
			{
				return;
			}
			m_objectsInTransaction.emplace(object->GetOriginalId());
		}

		void UpdateObjects(const Cloud::Model::LockNode &lockNode)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &cacheManager = framework.GetCacheManager();
			for (const auto &child : lockNode.GetChildren())
			{
				if (!child->IsDefault())
				{
					Base::Logger::Log(Base::LogLevel::Debug, "[SyncCloudTransaction] Updating ID for object in transaction: {} [{}] new ID: [{}]", child->GetName(), child->GetOriginalId().ToString(), child->GetId().ToString());
					m_objectsInTransaction.emplace(child->GetOriginalId());
					if (auto cachedObject = cacheManager.LookUpByRemoteId(child->GetOriginalId()))
					{
						if (cachedObject->GetId() == child->GetId())
						{
							continue;
						}

						cachedObject->SetModificationTime(child->GetModificationTime());

						if (cachedObject->GetType() != DataModel::DataType::Job)
						{
							cachedObject->SetId(child->GetId());
						}
						else
						{
							auto jobObject = std::static_pointer_cast<Cloud::Model::CloudJob>(cachedObject);
							jobObject->SetSceneRootId(child->GetId());
						}

						for (const auto &subChild : child->GetChildren())
						{
							if (subChild->GetType() == Cloud::Model::NodeType::CustomMetadata)
							{
								Base::Logger::Log(Base::LogLevel::Debug, "[SyncCloudTransaction] Updating custom metadata ID for object in transaction: {}[{}] [{}] new ID: [{}]",
										  child->GetName(),
										  child->GetOriginalId().ToString(),
										  subChild->GetOriginalId().ToString(),
										  subChild->GetId().ToString());
								auto &customMetadataNode = static_cast<Cloud::Model::CustomMetadataNode &>(*subChild.get());
								cachedObject->SetCustomMetadataId(customMetadataNode.GetId());
								cachedObject->SetCustomMetadataVersion(customMetadataNode.GetVersion());
							}
						}
						cacheManager.Store(cachedObject);
					}
				}
			}
		}

		void RollbackStaleTransaction()
		{
			Base::Logger::Log(Base::LogLevel::Debug, "[SyncCloudTransaction] Checking for pending transaction locks before starting sync cycle");
			// Rollback stale transactions
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();
			auto &configurationManager = framework.GetConfigurationManager();
			auto locks = graphQLManager.ListLocks(configurationManager.GetCloudJob());
			if (!locks || locks->GetType() != Cloud::Model::NodeType::LocksContainer)
			{
				Base::Logger::Log(Base::LogLevel::Error, "[SyncCloudTransaction] Query for pending locks failed");
				throw std::runtime_error("Query for pending locks failed");
			}

			const auto &children = locks->GetChildren();
			if (children.empty())
			{
				Base::Logger::Log(Base::LogLevel::Debug, "[SyncCloudTransaction] No pending transaction locks found, continuing");
				return;
			}

			const auto uidIt = std::find_if(children.cbegin(), children.cend(), [ownerId = graphQLManager.GetCurrentUser().userId](const Cloud::Model::Node::Ptr &child)
			{
				if (child && child->GetType() == Cloud::Model::NodeType::SceneLock)
				{
					const auto &lockInfo = static_cast<const Cloud::Model::LockNode &>(*child);
					return lockInfo.GetOwnerId() == ownerId;
				}
				return false;
			});

			if (uidIt == children.cend())
			{
				Base::Logger::Log(Base::LogLevel::Info, "[SyncCloudTransaction] Transaction is held by another user, sync cycle may be skipped");
				return;
			}

			// else

			const auto &lockInfo = static_cast<const Cloud::Model::LockNode &>(**uidIt);
			m_transactionId = lockInfo.GetId();
			Base::Logger::Log(Base::LogLevel::Warning, "[SyncCloudTransaction] Found stale transaction lock [{}] from previous sync cycle, rolling back transaction",
					  m_transactionId.ToString());
			Rollback();

			Base::Logger::Log(Base::LogLevel::Debug, "[SyncCloudTransaction] Stale transaction rolled back successfully");
		}

		void Begin()
		{
			Base::Logger::Log(Base::LogLevel::Debug, "[SyncCloudTransaction] Begin cloud transaction");

			RollbackStaleTransaction();
		}

		void Commit()
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();

			if (!m_transactionId.IsNull())
			{
				auto result = graphQLManager.CommitTransaction(m_transactionId);
				if (!result)
				{
					Base::Logger::Log(Base::LogLevel::Error, "[SyncCloudTransaction] Can't commit cloud transaction");
					throw std::runtime_error("Can't commit cloud transaction");
				}
				if (result->GetType() == Cloud::Model::NodeType::Error)
				{
					const auto &errorNode = static_cast<const Cloud::Model::ErrorNode &>(*result.get());
					Base::Logger::Log(Base::LogLevel::Error, "[SyncCloudTransaction] Can't commit cloud transaction: {}",
							  errorNode.GetMessage());
					throw std::runtime_error("Can't commit cloud transaction: " + errorNode.GetMessage());

				}
				if (result->GetId() != m_transactionId)
				{
					Base::Logger::Log(Base::LogLevel::Error, "[SyncCloudTransaction] Malformed commit transaction result");
					throw std::runtime_error("Malformed commit transaction result");
				}
				m_transactionId = Base::Uuid::Null();
			}
		}

		void Rollback()
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();

			if (!m_transactionId.IsNull())
			{
				auto result = graphQLManager.RollbackTransaction(m_transactionId);
				if (!result)
				{
					Base::Logger::Log(Base::LogLevel::Error, "[SyncCloudTransaction] Can't rollback cloud transaction");
					throw std::runtime_error("Can't rollback cloud transaction");
				}
				if (result->GetType() == Cloud::Model::NodeType::Error)
				{
					const auto &errorNode = static_cast<const Cloud::Model::ErrorNode &>(*result.get());
					Base::Logger::Log(Base::LogLevel::Error, "[SyncCloudTransaction] Can't rollback cloud transaction: {}",
							  errorNode.GetMessage());
					throw std::runtime_error("Can't rollback cloud transaction: " + errorNode.GetMessage());

				}
				if (result->GetId() != m_transactionId)
				{
					Base::Logger::Log(Base::LogLevel::Error, "[SyncCloudTransaction] Malformed rollback transaction result");
					throw std::runtime_error("Malformed rollback transaction result");
				}
				m_transactionId = Base::Uuid::Null();
			}
		}

	private:
		Base::Uuid m_transactionId;
		std::unordered_set<Base::Uuid> m_objectsInTransaction;
	};

	SyncCloudTransaction::SyncCloudTransaction()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	SyncCloudTransaction::~SyncCloudTransaction() = default;

	SyncCloudTransaction::Ptr SyncCloudTransaction::Create()
	{
		return Ptr(new SyncCloudTransaction);
	}

	void SyncCloudTransaction::Begin()
	{
		m_pImpl->Begin();
	}

	void SyncCloudTransaction::Commit()
	{
		m_pImpl->Commit();
	}

	void SyncCloudTransaction::Rollback()
	{
		m_pImpl->Rollback();
	}

	void SyncCloudTransaction::AddObjectsToCloudTransaction(Cloud::Model::CloudObject::Ptr object)
	{
		m_pImpl->AddObjectsToCloudTransaction(object);
	}

	void SyncCloudTransaction::UpdateObjectInTransaction(Cloud::Model::CloudObject::Ptr object)
	{
		m_pImpl->UpdateObjectInTransaction(object);
	}
}
