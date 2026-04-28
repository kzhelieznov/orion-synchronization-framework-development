//------------------------------------------------------------
// Name: TransactionObject.h
//
// Description: Header for TransactionObject class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_TRANSACTION_OBJECT_H__
#define __HEXAGON_ORION_SYNC_TRANSACTION_OBJECT_H__

#include "Base/Uuid.h"
#include "Cloud/Model/CloudObject.h"
#include <memory>
#include <vector>

namespace Hexagon::Orion::Sync
{
	class SyncTransaction;

	enum class TransactionObjectAction
	{
		None,
		SaveToCacheOnly,
		Save, // to cache and cloud
		Remove // from cache and cloud
	};

	constexpr std::string_view ToString(TransactionObjectAction transactionObjectAction);
	
	enum class TransactionObjectFreshness
	{
		Equal,
		CloudNewer,
		LocalNewer
	};

	class TransactionObject : public std::enable_shared_from_this<TransactionObject>
	{
		friend class SyncTransaction;
	public:
		using Ptr = std::shared_ptr<TransactionObject>;
		using WPtr = std::weak_ptr<TransactionObject>;

		/// monostate => no cloud object
		/// cloudId => cloud object not loaded
		/// cloudObject => cloud object is loaded
		using LoadableCloudObjectType = std::variant<std::monostate, Base::Uuid /*cloudId*/, Cloud::Model::CloudObject::Ptr>;

		enum ChangesSavePolicy { PolicyNoSave, PolicySaveToCacheOnly, PolicySave };

		TransactionObject(const TransactionObject &) = delete;
		TransactionObject &operator=(const TransactionObject &) = delete;
		virtual ~TransactionObject() = default;

		[[nodiscard]] bool IsLocalObjectNotSet() const;
		[[nodiscard]] bool IsCloudObjectNotSet() const;

		[[nodiscard]] Cloud::Model::CloudObject::CPtr GetLocalObject() const;
		[[nodiscard]] Cloud::Model::CloudObject::CPtr GetOrLoadCloudObject();
		[[nodiscard]] Cloud::Model::CloudObject::CPtr GetCloudObjectIfLoaded() const;
		[[nodiscard]] const Cloud::Model::CloudObject &GetRelevantObject() const;

		void SetTransactionAction(TransactionObjectAction action);
		[[nodiscard]] TransactionObjectAction GetTransactionAction() const;

		virtual void AttachToParent(TransactionObject::Ptr parentObject, ChangesSavePolicy savePolicy = PolicySave);
		virtual void DetachFromParent(ChangesSavePolicy savePolicy = PolicySave);
		[[nodiscard]] TransactionObject::Ptr GetParent() const;
		[[nodiscard]] const std::vector<TransactionObject::Ptr> &GetChildren() const;

		[[nodiscard]] TransactionObjectFreshness GetFreshness() const;
	
		void SaveToCache();
		void SaveToCloud(SyncTransaction &transaction);
		void CreateInCloud(SyncTransaction &transaction);

		void RemoveFromCache();
		void RemoveFromCloud(SyncTransaction &transaction);

		void AddOrUpdateSelfInCloudTransaction(SyncTransaction &transaction);

	protected:
		struct Params
		{
			Cloud::Model::CloudObject::Ptr localObject;
			LoadableCloudObjectType cloudObject;
			Cloud::Model::CloudObject::Ptr relevantObject;
			TransactionObjectAction action;
			TransactionObjectFreshness freshness;
			bool objectWasAddedToCloudTransaction;
		};

		explicit TransactionObject(Params &&params);

		virtual Cloud::Model::CloudObject::CPtr GetOrLoadCloudObjectInternal() = 0;

		void TraverseChildHierarchy(std::function<void(TransactionObject::Ptr)> callback);

		static constexpr std::optional<TransactionObjectAction> SavePolicyToAction(ChangesSavePolicy policy);

	protected:
		Cloud::Model::CloudObject::Ptr m_localSyncObject;
		LoadableCloudObjectType m_cloudSyncObject;
		Cloud::Model::CloudObject::Ptr m_relevantSyncObject;

		TransactionObject::WPtr m_parentObject;
		std::vector<TransactionObject::Ptr> m_childrenObjects;

		TransactionObjectAction m_transactionObjectAction = TransactionObjectAction::None;
		TransactionObjectFreshness m_freshness = TransactionObjectFreshness::Equal;

		bool m_objectWasAddedToCloudTransaction = false;
	};

	constexpr std::optional<TransactionObjectAction> TransactionObject::SavePolicyToAction(ChangesSavePolicy policy)
	{
		switch (policy)
		{
		case PolicySaveToCacheOnly:
			return TransactionObjectAction::SaveToCacheOnly;
		case PolicySave:
			return TransactionObjectAction::Save;
		default:
			return std::nullopt;
		}
	}

	constexpr std::string_view ToString(TransactionObjectAction transactionObjectAction)
	{
		using enum TransactionObjectAction;
		switch (transactionObjectAction)
		{
		case None:
			return "None";
		case SaveToCacheOnly:
			return "SaveToCacheOnly";
		case Save:
			return "Save";
		case Remove:
			return "Remove";
		default:
			return "Unknown";
		}
	}
}

#endif // __HEXAGON_ORION_SYNC_TRANSACTION_OBJECT_H__
