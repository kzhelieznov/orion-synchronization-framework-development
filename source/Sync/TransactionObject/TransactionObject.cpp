//------------------------------------------------------------
// Name: TransactionObject.cpp
//
// Description: Source file for TransactionObject class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Sync/TransactionObject/TransactionObject.h"
#include "Cloud/Model/CloudObject.h"
#include "Sync/SyncTransaction.h"
#include "SynchronizationFramework.h"
#include <stdexcept>
#include <variant>
#include <vector>

namespace Hexagon::Orion::Sync
{
	TransactionObject::TransactionObject(Params &&params)
		: m_localSyncObject(std::move(params.localObject))
		, m_cloudSyncObject(std::move(params.cloudObject))
		, m_relevantSyncObject(std::move(params.relevantObject))
		, m_transactionObjectAction(params.action)
		, m_freshness(params.freshness)
		, m_objectWasAddedToCloudTransaction(params.objectWasAddedToCloudTransaction)
	{}

	bool TransactionObject::IsLocalObjectNotSet() const
	{
		return !GetLocalObject();
	}

	bool TransactionObject::IsCloudObjectNotSet() const
	{
		return std::holds_alternative<std::monostate>(m_cloudSyncObject);
	}

	Cloud::Model::CloudObject::CPtr TransactionObject::GetLocalObject() const
	{
		return m_localSyncObject;
	}

	Cloud::Model::CloudObject::CPtr TransactionObject::GetOrLoadCloudObject()
	{
		return GetOrLoadCloudObjectInternal();
	}

	Cloud::Model::CloudObject::CPtr TransactionObject::GetCloudObjectIfLoaded() const
	{
		if (IsCloudObjectNotSet())
		{
			return nullptr;
		}

		if (const auto *cloudObject = std::get_if<Cloud::Model::CloudObject::Ptr>(&m_cloudSyncObject))
		{
			return *cloudObject;
		}
		return nullptr;
	}

	const Cloud::Model::CloudObject &TransactionObject::GetRelevantObject() const
	{
		return *m_relevantSyncObject;
	}

	void TransactionObject::SetTransactionAction(TransactionObjectAction action)
	{
		if (static_cast<int>(m_transactionObjectAction) > static_cast<int>(action))
		{
			return;
		}
		m_transactionObjectAction = action;
	}

	TransactionObjectAction TransactionObject::GetTransactionAction() const
	{
		return m_transactionObjectAction;
	}

	void TransactionObject::AttachToParent(TransactionObject::Ptr parentObject, ChangesSavePolicy savePolicy)
	{
		if (const auto action = SavePolicyToAction(savePolicy))
		{
			SetTransactionAction(*action);
			parentObject->SetTransactionAction(*action);
			if (const auto currParentObject = m_parentObject.lock())
			{
				currParentObject->SetTransactionAction(*action);
			}
		}

		DetachFromParent(PolicyNoSave);

		parentObject->m_childrenObjects.push_back(shared_from_this());
		m_parentObject = parentObject;
	}

	void TransactionObject::DetachFromParent(ChangesSavePolicy savePolicy)
	{
		if (const auto action = SavePolicyToAction(savePolicy))
		{
			SetTransactionAction(*action);
			if (const auto currParentObject = m_parentObject.lock())
			{
				currParentObject->SetTransactionAction(*action);
			}
		}

		if (const auto currParentObject = m_parentObject.lock())
		{
			std::erase_if(
				currParentObject->m_childrenObjects,
				[self = shared_from_this()](const TransactionObject::Ptr &transcationChild) 
				{ 
					return transcationChild == self; 
				}
			);
			m_parentObject.reset();
		}
	}

	TransactionObject::Ptr TransactionObject::GetParent() const
	{
		return m_parentObject.lock();
	}

	const std::vector<TransactionObject::Ptr> &TransactionObject::GetChildren() const
	{
		return m_childrenObjects;
	}

	TransactionObjectFreshness TransactionObject::GetFreshness() const
	{
		return m_freshness;
	}

	void TransactionObject::SaveToCache()
	{
		auto &framework = Orion::SynchronizationFramework::GetInstance();
		auto &cacheManager = framework.GetCacheManager();

		cacheManager.Store(m_relevantSyncObject);
	}

	void TransactionObject::SaveToCloud(SyncTransaction &transaction)
	{
		if (!GetRelevantObject().GetId())
		{
			throw std::runtime_error("Can't save object without cloud id to cloud");
		}

		AddOrUpdateSelfInCloudTransaction(transaction);

		if (!m_relevantSyncObject->Store())
		{
			throw std::runtime_error(
				std::format("[TransactionObject] Failed to save {}[{}]", m_relevantSyncObject->GetName(), m_relevantSyncObject->GetId().ToString())
			);
		}
	}

	void TransactionObject::CreateInCloud(SyncTransaction &transaction)
	{
		if (GetRelevantObject().GetId())
		{
			throw std::runtime_error("Can't create object in cloud that already exists");
		}

		if (const auto parent = GetParent())
		{
			parent->AddOrUpdateSelfInCloudTransaction(transaction);
		}

		if (!m_relevantSyncObject->Store())
		{
			throw std::runtime_error(
				std::format("[TransactionObject] Failed to create object in cloud {}[{}]", m_relevantSyncObject->GetName(), m_relevantSyncObject->GetLocalId().ToString())
			);
		}

		SaveToCache();

		// Object will inherit parent transaction
		m_objectWasAddedToCloudTransaction = true;
	}

	void TransactionObject::RemoveFromCache()
	{
		assert(m_relevantSyncObject);

		auto &framework = Orion::SynchronizationFramework::GetInstance();
		auto &cacheManager = framework.GetCacheManager();

		cacheManager.Erase(m_relevantSyncObject->GetLocalId());
	}

	void TransactionObject::RemoveFromCloud(SyncTransaction &transaction)
	{
		assert(m_relevantSyncObject);

		if (m_relevantSyncObject->GetId().IsNull())
		{
			throw std::runtime_error(std::format("[TransactionObject] Cant remove {} object without cloud id", m_relevantSyncObject->GetName()));
		}

		AddOrUpdateSelfInCloudTransaction(transaction);

		m_relevantSyncObject->Remove();
	}	

	void TransactionObject::AddOrUpdateSelfInCloudTransaction(SyncTransaction &transaction)
	{
		if (GetRelevantObject().GetId().IsNull())
		{
			return;
		}

		auto &framework = Orion::SynchronizationFramework::GetInstance();
		auto &cacheManager = framework.GetCacheManager();

		if (m_objectWasAddedToCloudTransaction)
		{
			transaction.UpdateObjectInTransaction(m_relevantSyncObject);
			return;
		}

		// Update child objects in cache for SyncCloudTransaction
		TraverseChildHierarchy([&cacheManager](TransactionObject::Ptr transactionObject)
		{
			if (transactionObject->GetRelevantObject().GetId())
			{
				cacheManager.Store(transactionObject->m_relevantSyncObject);
			}
		});

		transaction.AddObjectsToCloudTransaction(m_relevantSyncObject);

		// Update CloudId
		TraverseChildHierarchy(
			[&cacheManager](TransactionObject::Ptr transactionObject)
			{
				if (transactionObject->GetRelevantObject().GetOriginalId())
				{
					const auto cacheObject = cacheManager.LookUpByRemoteId(transactionObject->GetRelevantObject().GetOriginalId());
					if (!cacheObject)
					{
						throw std::runtime_error(
							std::format(
								"[TransactionObject] Failed to add {}[{}] object in transaction",
								transactionObject->GetRelevantObject().GetName(),
								transactionObject->GetRelevantObject().GetLocalId().ToString()
							)
						);
					}

					transactionObject->m_relevantSyncObject = cacheObject;
					transactionObject->m_objectWasAddedToCloudTransaction = true;
				}
			}
		);
	}

	void TransactionObject::TraverseChildHierarchy(std::function<void(TransactionObject::Ptr)> callback)
	{
		std::vector<TransactionObject::Ptr> stack;
		stack.push_back(shared_from_this());

		while (!stack.empty())
		{
			auto current = stack.back();
			stack.pop_back();

			callback(current);

			const auto &children = current->GetChildren();
			for (auto it = children.rbegin(); it != children.rend(); ++it)
			{
				stack.push_back(*it);
			}
		}
	}
} // namespace Hexagon::Orion::Sync
