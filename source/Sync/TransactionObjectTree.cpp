//------------------------------------------------------------
// Name: TransactionObjectTree.cpp
//
// Description: TransactionObjectTree class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Sync/TransactionObjectTree.h"

#include "Base/Logger.h"
#include "Base/Uuid.h"
#include "Cloud/Model/CacheManager.h"
#include "Cloud/Model/CloudBundle.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudScan.h"
#include "Cloud/Model/CloudSetup.h"
#include "Cloud/Model/Node.h"
#include "Configuration/ConfigurationManager.h"
#include "DataModel/DataTypes.h"
#include "Helpers/Comparison.h"
#include "Sync/SyncTransaction.h"
#include "Sync/TransactionObject/TransactionBundle.h"
#include "Sync/TransactionObject/TransactionJob.h"
#include "Sync/TransactionObject/TransactionObject.h"
#include "Sync/TransactionObject/TransactionScan.h"
#include "Sync/TransactionObject/TransactionSetup.h"
#include "SynchronizationFramework.h"

#include <format>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <ranges>
#include <vector>

namespace Hexagon::Orion::Sync
{
	struct TransactionObjectTree::Impl
	{
		Impl(SyncTransaction &transaction)
		{
			Generate(transaction);
		}

		void AddResolvedTransactionObject(TransactionObject::Ptr transactionObject)
		{
			auto storeById = [this](const Base::Uuid &id, const TransactionObject::Ptr &transactionObject)
			{
				if (!id.IsNull())
				{
					m_resolvedTransactionObjects[id] = transactionObject;
				}
			};

			auto storeByCloudObject = [storeById](const Cloud::Model::CloudObject &object, const TransactionObject::Ptr &transactionObject)
			{
				storeById(object.GetId(), transactionObject);
				storeById(object.GetLocalId(), transactionObject);
				storeById(object.GetOriginalId(), transactionObject);
				for (const auto &[_, remoteId] : object.GetRemoteIds())
				{
					storeById(remoteId, transactionObject);
				}
			};

			if (!transactionObject->IsLocalObjectNotSet())
			{
				if (const auto localObject = transactionObject->GetLocalObject())
				{
					storeByCloudObject(*localObject, transactionObject);
				}
			}

			if (!transactionObject->IsCloudObjectNotSet())
			{
				if (const auto cloudObject = transactionObject->GetOrLoadCloudObject())
				{
					storeByCloudObject(*cloudObject, transactionObject);
				}
			}

			const auto &relevantObject = transactionObject->GetRelevantObject();
			storeByCloudObject(relevantObject, transactionObject);
		}

		TransactionObject::Ptr GetTransactionObjectByCloudObject(const Cloud::Model::CloudObject &object) const
		{
			auto tryFind = [&](const Base::Uuid &id) -> TransactionObject::Ptr
			{
				if (!id.IsNull())
				{
					auto it = m_resolvedTransactionObjects.find(id);
					if (it != m_resolvedTransactionObjects.end())
					{
						return it->second;
					}
				}
				return nullptr;
			};

			for (const auto &id : {object.GetId(), object.GetLocalId(), object.GetOriginalId()})
			{
				if (const auto transactionObject = tryFind(id))
				{
					return transactionObject;
				}
			}

			return nullptr;
		}

		TransactionObject::Ptr GetTransactionObjectByAnyId(const Base::Uuid &objectId)
		{
			if (!objectId.IsNull())
			{
				auto it = m_resolvedTransactionObjects.find(objectId);
				if (it != m_resolvedTransactionObjects.end())
				{
					return it->second;
				}
			}
			return nullptr;
		}

		TransactionJob::Ptr GetRootTransactionJob() const
		{
			return m_rootTransactionJob;
		}

		template <class CloudObjectT, class TransactionT>
		typename TransactionT::Ptr CreateTransactionObjectFromCloudNode(const Cloud::Model::Node &node, TransactionObject::Ptr transactionParent)
		{
			using namespace Helpers::Comparison;
			constexpr unsigned kTimestampComparisonPrecision = 5;

			auto &framework = SynchronizationFramework::GetInstance();
			auto &cacheManager = framework.GetCacheManager();

			const auto &cloudId = node.GetId();
			auto localObject = std::dynamic_pointer_cast<CloudObjectT>(cacheManager.LookUpByRemoteId(cloudId));

			typename TransactionT::Ptr transactionObject;

			// If cloud object is relevant, then it should be loaded from cloud
			// except if local and cloud is both relevant. in this case just take local object
			if (!localObject)
			{
				auto cloudObject = CloudObjectT::Load(cloudId);
				if (!cloudObject)
				{
					throw std::runtime_error(std::format("[TransactionObjectTree] Both local and cloud objects are absent for {}", cloudId.ToString()));
				}
				transactionObject = TransactionT::Create(
					{ .localObject = nullptr,
					  .cloudObject = cloudObject,
					  .relevantObject = std::static_pointer_cast<CloudObjectT>(cloudObject->Clone()),
					  .action = TransactionObjectAction::SaveToCacheOnly,
					  .freshness = TransactionObjectFreshness::CloudNewer }
				);

				// Some systems rely on cache
				transactionObject->SaveToCache();
			}
			else
			{
				if (localObject->GetId().IsNull())
				{
					localObject->SetId(cloudId);
					cacheManager.Store(localObject);
				}

				const auto cloudModificationTime = node.GetModificationTime();
				const auto localModificationTime = localObject->GetModificationTime();

				if (TimestampGreaterThan(cloudModificationTime, localModificationTime, kTimestampComparisonPrecision))
				{
					auto cloudObject = CloudObjectT::Load(cloudId);
					if (!cloudObject)
					{
						throw std::runtime_error(std::format("[TransactionObjectTree] Failed to load cloud object {}, falling back to local", cloudId.ToString()));
					}

					transactionObject = TransactionT::Create(
						{ .localObject = localObject,
						  .cloudObject = cloudObject,
						  .relevantObject = std::static_pointer_cast<CloudObjectT>(cloudObject->Clone()),
						  .action = TransactionObjectAction::SaveToCacheOnly,
						  .freshness = TransactionObjectFreshness::CloudNewer }
					);
				}
				else if (TimestampLessThan(cloudModificationTime, localModificationTime, kTimestampComparisonPrecision))
				{
					transactionObject = TransactionT::Create(
						{ .localObject = localObject,
						  .cloudObject = cloudId,
						  .relevantObject = std::static_pointer_cast<CloudObjectT>(localObject->Clone()),
						  .action = TransactionObjectAction::Save,
						  .freshness = TransactionObjectFreshness::LocalNewer }
					);
				}
				else
				{
					transactionObject = TransactionT::Create(
						{ .localObject = localObject,
						  .cloudObject = cloudId,
						  .relevantObject = std::static_pointer_cast<CloudObjectT>(localObject->Clone()),
						  .action = TransactionObjectAction::None,
						  .freshness = TransactionObjectFreshness::Equal }
					);
				}
			}

			if (transactionParent)
			{
				transactionObject->AttachToParent(transactionParent, TransactionObject::PolicyNoSave);
			}

			AddResolvedTransactionObject(transactionObject);

			return transactionObject;
		}

		void ProcessCloudNode(DataModel::DataType type, TransactionObject::Ptr transactionParent, const Cloud::Model::Node &node)
		{
			using namespace Cloud;

			const auto getSupportedDataType = [](Model::NodeType nodeType) -> std::optional<DataModel::DataType>
			{
				using enum Cloud::Model::NodeType;
				switch (nodeType) {
					case SceneGroupNode: return DataModel::DataType::Setup;
					case SceneLeafNode: return DataModel::DataType::Scan;
					default: return std::nullopt;
				}
				return std::nullopt;
			};

			if (!node.IsDefault())
			{
				return;
			}

			TransactionObject::Ptr transactionObject;
			switch (type)
			{
			case DataModel::DataType::Bundle:
				transactionObject = CreateTransactionObjectFromCloudNode<Model::CloudBundle, TransactionBundle>(node, transactionParent);
				break;
			case DataModel::DataType::Setup:
				transactionObject = CreateTransactionObjectFromCloudNode<Model::CloudSetup, TransactionSetup>(node, transactionParent);
				break;
			case DataModel::DataType::Scan:
				transactionObject = CreateTransactionObjectFromCloudNode<Model::CloudScan, TransactionScan>(node, transactionParent);
				break;
			default:
				return;
			}

			for (const auto &child : node.GetChildren())
			{
				if (!child)
				{
					continue;
				}

				if (const auto childDataType = getSupportedDataType(child->GetType()))
				{
					ProcessCloudNode(*childDataType, transactionObject, *child.get());
				}
			}
		}

		void ProcessCloudObjects()
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &configurationManager = framework.GetConfigurationManager();
			auto &graphQLManager = framework.GetGraphQLManager();
            auto sceneModificationTree = graphQLManager.GetModificationTree(configurationManager.GetCloudJob());
			if (!sceneModificationTree)
			{
				throw std::runtime_error("Can't load modification tree from HxDR");
			}

			// Create root job TransactionObject
			m_rootTransactionJob = CreateTransactionObjectFromCloudNode<Cloud::Model::CloudJob, TransactionJob>(*sceneModificationTree.get(), nullptr);
			m_rootTransactionJob->SetTransactionAction(TransactionObjectAction::SaveToCacheOnly);
			if (!m_rootTransactionJob)
			{
				throw std::runtime_error("[TransactionObjectTree] Failed to resolve transaction object");
			}

			const auto &jobRootNode = sceneModificationTree->GetChildren();
			if (jobRootNode.size() != 1)
			{
				// not possible
				throw std::runtime_error("Malformed data");
			}

			const auto &setupsOrBundles = jobRootNode[0]->GetChildren();
			for (const auto &setupOrBundle : setupsOrBundles)
			{
				if (!setupOrBundle->IsDefault())
				{
					continue;
				}
				const auto &scansOrSetups = setupOrBundle->GetChildren();
				if (scansOrSetups.empty())
				{
					// invalid node
					continue;
				}
				// is bundle if there are underlying scans
				// FIXME: Filter out tags
				bool isBundle = scansOrSetups[0]->GetType() == Cloud::Model::NodeType::SceneGroupNode;
				if (isBundle)
				{
					ProcessCloudNode(DataModel::DataType::Bundle, m_rootTransactionJob, *setupOrBundle.get());
				}
				else
				{
					ProcessCloudNode(DataModel::DataType::Setup, m_rootTransactionJob, *setupOrBundle.get());
				}
			}
		}

		template <class CloudObjectT, typename TransactionT>
		TransactionObject::Ptr CreateTransactionObjectFromLocalCloudObject(TransactionObject::Ptr parentTransaction, const Base::Uuid &childLocalId)
		{
			auto &cacheManager = SynchronizationFramework::GetInstance().GetCacheManager();

			auto localChild = std::dynamic_pointer_cast<CloudObjectT>(cacheManager.LookUp(childLocalId));
			if (!localChild)
			{
				return nullptr;
			}

			if (auto resolvedTransaction = GetTransactionObjectByCloudObject(*localChild))
			{
				// Reparent handle
				if (parentTransaction != resolvedTransaction->GetParent() && parentTransaction->GetFreshness() == TransactionObjectFreshness::LocalNewer)
				{
					resolvedTransaction->AttachToParent(parentTransaction);
				}

				// Already resolved from cloud tree
				return resolvedTransaction;
			}

			typename TransactionT::Ptr transactionObject;
			if (const auto &remoteId = localChild->GetId(); !remoteId.IsNull())
			{
				// Local only that was deleted on cloud
				const auto relevantObject = std::static_pointer_cast<CloudObjectT>(localChild->Clone());
				relevantObject->SetId(Base::Uuid::Null());

				transactionObject = TransactionT::Create(
					{ .localObject = localChild,
					  .cloudObject = std::monostate{},
					  .relevantObject = relevantObject,
					  .action = TransactionObjectAction::Remove,
					  .freshness = TransactionObjectFreshness::Equal }
				);
			}
			else
			{
				const auto relevantObject = std::static_pointer_cast<CloudObjectT>(localChild->Clone());

				transactionObject = TransactionT::Create(
					 {
						 .localObject = localChild,
						 .cloudObject = std::monostate{},
						 .relevantObject = relevantObject,
						 .action = TransactionObjectAction::Save,
						 .freshness = TransactionObjectFreshness::LocalNewer
					 }
				);
			}

			transactionObject->AttachToParent(parentTransaction);

			AddResolvedTransactionObject(transactionObject);

			return transactionObject;
		}

		void ProcessLocalOnlyTransactionChildren(TransactionObject::Ptr parentTransaction, const Base::Uuid &childLocalId)
		{
			using namespace Cloud::Model;
			using namespace DataModel;

			auto &cacheManager = SynchronizationFramework::GetInstance().GetCacheManager();

			const auto localObject = cacheManager.LookUp(childLocalId);
			if (const auto localBundle = std::dynamic_pointer_cast<CloudBundle>(localObject))
			{
				const auto transactionObject = CreateTransactionObjectFromLocalCloudObject<CloudBundle, TransactionBundle>(parentTransaction, childLocalId);
				if (!transactionObject)
				{
					return;
				}

				for (const auto &childId : localBundle->GetSetupIds())
				{
					ProcessLocalOnlyTransactionChildren(transactionObject, childId);
				}
			}
			else if (const auto localSetup = std::dynamic_pointer_cast<CloudSetup>(localObject))
			{
				const auto transactionObject = CreateTransactionObjectFromLocalCloudObject<CloudSetup, TransactionSetup>(parentTransaction, childLocalId);
				if (!transactionObject)
				{
					return;
				}

				for (const auto &scanId : localSetup->GetScanIds())
				{
					ProcessLocalOnlyTransactionChildren(transactionObject, scanId);
				}
			}
			else if (const auto localScan = std::dynamic_pointer_cast<CloudScan>(localObject))
			{
				CreateTransactionObjectFromLocalCloudObject<CloudScan, TransactionScan>(parentTransaction, childLocalId);
			}
			else 
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[TransactionObjectTree] Unknown cloud object");
			}
		}

		void ProcessLocalOnlyObjects()
		{
			using namespace Cloud::Model;

			auto &framework = Orion::SynchronizationFramework::GetInstance();
			auto &cacheManager = framework.GetCacheManager();

			const auto bundleSetupFilter = [&cacheManager](const Base::Uuid &localId)
			{
				const auto localSetup = std::dynamic_pointer_cast<CloudSetup>(cacheManager.LookUp(localId));
				if (!localSetup)
				{
					return false;
				}

				return localSetup->GetParentBundleId().IsNull();
			};

			if (!m_rootTransactionJob || m_rootTransactionJob->IsLocalObjectNotSet())
			{
				return;
			}

			const auto localJob = m_rootTransactionJob->GetLocalObject();
			const auto bundleIds = localJob->GetBundleIds();
			auto setupIdsRange = localJob->GetSetupIds() | std::views::filter(bundleSetupFilter);
			const auto setupIds = std::vector(setupIdsRange.begin(), setupIdsRange.end());

			for (const auto &bundleId : bundleIds)
			{
				ProcessLocalOnlyTransactionChildren(m_rootTransactionJob, bundleId);
			}

			for (const auto &setupId : setupIds)
			{
				ProcessLocalOnlyTransactionChildren(m_rootTransactionJob, setupId);
			}
		}

		void SyncRemoteJobProperties(SyncTransaction &transaction, TransactionJob &transactionJob)
		{
			using enum Hexagon::Orion::Sync::TransactionObjectFreshness; 

			const auto olderJob = std::invoke([&transactionJob] () -> Cloud::Model::CloudJob::CPtr 
			{
				if (transactionJob.GetFreshness() == CloudNewer)
				{
					return transactionJob.GetLocalObject();
				}
				else if (transactionJob.GetFreshness() == LocalNewer)
				{
					return transactionJob.GetOrLoadCloudObject();
				}
				return nullptr;
			});
			if (!olderJob)
			{
				return;
			}

			bool remoteJobListWasChanged = false;

			// TransactionObject::PolicyNoSave is used here because the job must be saved to the cloud manually at this point.
			// Objects like CloudSetup rely on this during their ::Store() operation.
			transactionJob.ChangeRelevantObject([&olderJob, &remoteJobListWasChanged](Cloud::Model::CloudJob &relevantJob) 
			{ 
				const auto &newerRemoteJobIds = relevantJob.GetRemoteJobIds();
				for (const auto &olderRemoteJobId : olderJob->GetRemoteJobIds())
				{
					if (!newerRemoteJobIds.contains(olderRemoteJobId))
					{
						relevantJob.SetRemoteJobProperties(olderRemoteJobId, olderJob->GetRemoteJobProperties(olderRemoteJobId));
						remoteJobListWasChanged = true;
					}
				}
			}, TransactionObject::PolicyNoSave);

			if (transactionJob.GetFreshness() == CloudNewer && remoteJobListWasChanged)
			{
				transactionJob.SaveToCloud(transaction);
				transactionJob.SaveToCache();
			} 
			else if (transactionJob.GetFreshness() == CloudNewer && !remoteJobListWasChanged)
			{
				transactionJob.SaveToCache();
			}
			else if(transactionJob.GetFreshness() == LocalNewer)
			{
				transactionJob.SaveToCloud(transaction);
				transactionJob.SaveToCache();
			}
		}

		void UploadLocalOnlyObjects(SyncTransaction &transaction, TransactionObject::Ptr transactionObject)
		{
			if (!transactionObject)
			{
				return;
			}

			if (transactionObject->GetRelevantObject().GetId().IsNull() && transactionObject->GetTransactionAction() != TransactionObjectAction::Remove)
			{
				transactionObject->CreateInCloud(transaction);
				AddResolvedTransactionObject(transactionObject);
			}

			for (const auto &transactionChild : transactionObject->GetChildren())
			{
				UploadLocalOnlyObjects(transaction, transactionChild);
			}
		}

		void Generate(SyncTransaction &transaction)
		{
			m_resolvedTransactionObjects.clear();
			ProcessCloudObjects();
			ProcessLocalOnlyObjects();
			SyncRemoteJobProperties(transaction, *m_rootTransactionJob);
			UploadLocalOnlyObjects(transaction, m_rootTransactionJob);

			LogTree("Object tree after \"Tree generation\" stage");
		}

		void ProcessObjectSaveAction(TransactionObject::Ptr transactionObject, SyncTransaction &transaction)
		{
			using enum TransactionObjectAction;
			const auto action = transactionObject->GetTransactionAction();

			if (action == Save)
			{
				Base::Logger::Log(
					Base::LogLevel::Debug,
					"[TransactionObjectTree] Save object {}[{}]",
					transactionObject->GetRelevantObject().GetName(),
					transactionObject->GetRelevantObject().GetId().ToString()
				);

				transactionObject->SaveToCloud(transaction);
				transactionObject->SaveToCache();
			}
			else if (action == SaveToCacheOnly)
			{
				Base::Logger::Log(
					Base::LogLevel::Debug,
					"[TransactionObjectTree] Save to cache object {}[{}]",
					transactionObject->GetRelevantObject().GetName(),
					transactionObject->GetRelevantObject().GetId().ToString()
				);

				transactionObject->SaveToCache();
			}

			const auto children = transactionObject->GetChildren();
			for (const auto &child : children)
			{
				ProcessObjectSaveAction(child, transaction);
			}
		}

		void ProcessObjectRemoveAction(TransactionObject::Ptr transactionObject, SyncTransaction &transaction)
		{
			using enum TransactionObjectAction;
			const auto action = transactionObject->GetTransactionAction();

			// Remove validation
			if (action == Remove)
			{
				for (const auto &transactionChild : transactionObject->GetChildren())
				{
					if (transactionChild->GetTransactionAction() != TransactionObjectAction::Remove)
					{
						Base::Logger::Log(Base::LogLevel::Warning, "[TransactionObjectTree] If parent was removed, children must be removed too");
					}
				}
			}

			const auto children = transactionObject->GetChildren();
			for (const auto &child : children)
			{
				ProcessObjectRemoveAction(child, transaction);
			}

			// Down-top remove processing
			if (action == Remove)
			{
				Base::Logger::Log(
					Base::LogLevel::Debug,
					"[TransactionObjectTree] Remove object {}[{}]",
					transactionObject->GetRelevantObject().GetName(),
					transactionObject->GetRelevantObject().GetId().ToString()
				);

				transactionObject->DetachFromParent();
				if (!transactionObject->GetRelevantObject().GetId().IsNull())
				{
					transactionObject->RemoveFromCloud(transaction);
				}
				transactionObject->RemoveFromCache();
			}
		}

		void ProcessObjectActions(SyncTransaction &transaction)
		{
			if (!m_rootTransactionJob)
			{
				return;
			}

			LogTree("Object tree before \"Process object actions\" stage");

			ProcessObjectSaveAction(m_rootTransactionJob, transaction);
			ProcessObjectRemoveAction(m_rootTransactionJob, transaction);

			LogTree("Object tree after \"Process object actions\" stage");
		}

		void LogTree(std::string_view title) const
		{
			std::stringstream sstr;

			std::function<void(TransactionObject::Ptr, int)> processTreeToStream;
			processTreeToStream = [&processTreeToStream, &sstr](TransactionObject::Ptr transactionObject, int deep)
			{
				for (int i = 0; i < deep; ++i)
				{
					sstr << "-";
				}
				sstr << "> " << transactionObject->GetRelevantObject().GetName() 
					 << "[" << transactionObject->GetRelevantObject().GetId() << "]"
					 << "[" << transactionObject->GetRelevantObject().GetLocalId() << "]: "
					 << ToString(transactionObject->GetTransactionAction()) << std::endl;
				for (const auto &child : transactionObject->GetChildren())
				{
					processTreeToStream(child, deep + 1);
				}
			};
			processTreeToStream(m_rootTransactionJob, 0);

			Base::Logger::Log(Base::LogLevel::Debug, 
				"{} :\n"
				"-----------------------------------------\n"
				"{}"
				"-----------------------------------------"
				, title, sstr.str());
		}

		TransactionBundle::Ptr CreateNewTransactionBundle(SyncTransaction &transaction, TransactionJob::Ptr transactionParentJob)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &cacheManager = framework.GetCacheManager();

			if (!transactionParentJob)
			{
				Base::Logger::Log(Base::LogLevel::Error, "[TransactionObjectTree] Failed to create transaction bundle: transactionJob is null");
				return nullptr;
			}

			const auto localBundle = std::make_shared<Cloud::Model::CloudBundle>();
			localBundle->SetName(std::format("Bundle {:03}", transactionParentJob->GetRelevantObject().GetBundleIds().size() + 1));
			localBundle->SetLocalId(Base::Uuid::Random());
			localBundle->SetParentJobId(transactionParentJob->GetRelevantObject().GetLocalId());

			transactionParentJob->AddOrUpdateSelfInCloudTransaction(transaction);
			const auto relevantObject = std::static_pointer_cast<Cloud::Model::CloudBundle>(localBundle->Clone());
			if (!relevantObject->Store())
			{
				return nullptr;
			}
			cacheManager.Store(relevantObject);

			auto newTransactionBundle = TransactionBundle::Create(
				{
					.localObject = localBundle,
					.cloudObject = std::monostate{},
					.relevantObject = relevantObject,
					.action = TransactionObjectAction::Save,
					.freshness = TransactionObjectFreshness::LocalNewer,
					.objectWasAddedToCloudTransaction = true
				}
			);

			AddResolvedTransactionObject(newTransactionBundle);

			newTransactionBundle->AttachToParent(transactionParentJob);

			return newTransactionBundle;
		}

	private:
		TransactionJob::Ptr m_rootTransactionJob;
		std::unordered_map<Base::Uuid, TransactionObject::Ptr> m_resolvedTransactionObjects;
	};

	TransactionObjectTree::TransactionObjectTree(SyncTransaction &transaction)
		: m_pImpl(std::make_unique<Impl>(transaction))
	{
	}

	TransactionObjectTree::~TransactionObjectTree() = default;

	TransactionObjectTree::Ptr TransactionObjectTree::Create(SyncTransaction &transaction)
	{
		return Ptr(new TransactionObjectTree(transaction));
	}

	TransactionJob::Ptr TransactionObjectTree::GetRootTransactionJob() const
	{
		return m_pImpl->GetRootTransactionJob();
	}

	TransactionObject::Ptr TransactionObjectTree::GetTransactionObjectByAnyId(const Base::Uuid &objectId)
	{
		return m_pImpl->GetTransactionObjectByAnyId(objectId);
	}

	void TransactionObjectTree::ProcessObjectActions(SyncTransaction &transaction)
	{
		m_pImpl->ProcessObjectActions(transaction);
	}

	TransactionBundle::Ptr TransactionObjectTree::CreateNewTransactionBundle(SyncTransaction &transaction, TransactionJob::Ptr transactionParentJob)
	{
		return m_pImpl->CreateNewTransactionBundle(transaction, transactionParentJob);
	}
}
