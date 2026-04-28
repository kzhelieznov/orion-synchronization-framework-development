//------------------------------------------------------------
// Name: TransactionScan.cpp
//
// Description: TransactionScan class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Sync/TransactionObject/TransactionScan.h"

#include "Base/Uuid.h"
#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudScan.h"
#include "Cloud/Model/CloudSetup.h"
#include "Sync/TransactionObject/TransactionObject.h"
#include "Sync/TransactionObject/TransactionSetup.h"
#include <memory>
#include <variant>

namespace Hexagon::Orion::Sync
{
	TransactionScan::TransactionScan(Params &&params)
		: TransactionObject({
			.localObject = std::move(params.localObject),
			.cloudObject = std::move(params.cloudObject),
			.relevantObject = std::move(params.relevantObject),
			.action = params.action,
			.freshness = params.freshness,
			.objectWasAddedToCloudTransaction = params.objectWasAddedToCloudTransaction
		})
	{}

	TransactionScan::Ptr TransactionScan::Create(Params &&params)
	{
		if (!params.relevantObject)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[TransactionScan] Relevant object must be always set");
			return nullptr;
		}

		if (params.localObject && params.localObject->IsDeleted())
		{
			params.action = TransactionObjectAction::Remove;
		}

		auto transactionObject = Ptr(new TransactionScan(std::move(params)));

		transactionObject->ChangeRelevantObject([](Cloud::Model::CloudScan &relevantScan){
			relevantScan.SetParentSetupId(Base::Uuid::Null());
		}, PolicyNoSave);

		return transactionObject;
	}

	void TransactionScan::AttachToParent(TransactionObject::Ptr parentObject, ChangesSavePolicy savePolicy)
	{
		TransactionObject::AttachToParent(parentObject, savePolicy);

		if (auto parentSetup = std::dynamic_pointer_cast<TransactionSetup>(parentObject))
		{
			ChangeRelevantObject([&](Cloud::Model::CloudScan &scan) {
				scan.SetParentSetupId(parentSetup->GetRelevantObject().GetLocalId());
			}, savePolicy);
			parentSetup->ChangeRelevantObject([&](Cloud::Model::CloudSetup &setup) {
				setup.AddScan(GetRelevantObject().GetLocalId());
			}, savePolicy);
		}
	}

	void TransactionScan::DetachFromParent(ChangesSavePolicy savePolicy)
	{
		if (auto parent = GetParent())
		{
			if (auto parentSetup = std::dynamic_pointer_cast<TransactionSetup>(parent))
			{
				parentSetup->ChangeRelevantObject([&](Cloud::Model::CloudSetup &setup) {
					setup.RemoveScan(GetRelevantObject().GetLocalId());
				}, savePolicy);
				ChangeRelevantObject([](Cloud::Model::CloudScan &scan) {
					scan.SetParentSetupId({});
				}, savePolicy);
			}
		}

		TransactionObject::DetachFromParent(savePolicy);
	}

	Cloud::Model::CloudScan::CPtr TransactionScan::GetLocalObject() const
	{
		return std::static_pointer_cast<const Cloud::Model::CloudScan>(m_localSyncObject);
	}

	Cloud::Model::CloudScan::CPtr TransactionScan::GetOrLoadCloudObject() 
	{
		return std::static_pointer_cast<const Cloud::Model::CloudScan>(TransactionObject::GetOrLoadCloudObject());
	}

	Cloud::Model::CloudScan::CPtr TransactionScan::GetCloudObjectIfLoaded() const 
	{
		return std::static_pointer_cast<const Cloud::Model::CloudScan>(TransactionObject::GetCloudObjectIfLoaded());
	}

	const Cloud::Model::CloudScan &TransactionScan::GetRelevantObject() const
	{
		return static_cast<const Cloud::Model::CloudScan &>(*m_relevantSyncObject);
	}

	void TransactionScan::ChangeRelevantObject(const std::function<void(Cloud::Model::CloudScan &)> &func, ChangesSavePolicy savePolicy)
	{
		func(static_cast<Cloud::Model::CloudScan &>(*m_relevantSyncObject));
		if (const auto action = SavePolicyToAction(savePolicy))
		{
			SetTransactionAction(*action);
		}
	}

	Cloud::Model::CloudObject::CPtr TransactionScan::GetOrLoadCloudObjectInternal()
	{
		if (IsCloudObjectNotSet())
		{
			return nullptr;
		}
		else if (const auto *cloudId = std::get_if<Base::Uuid>(&m_cloudSyncObject))
		{
			const auto cloudObject = Cloud::Model::CloudScan::Load(*cloudId);
			m_cloudSyncObject = cloudObject;
			return cloudObject;
		}
		else if (const auto *cloudObject = std::get_if<Cloud::Model::CloudObject::Ptr>(&m_cloudSyncObject))
		{
			return std::static_pointer_cast<Cloud::Model::CloudScan>(*cloudObject);
		}

		[[unlikely]]
		return nullptr;
	}
} // namespace Hexagon::Orion::Sync
