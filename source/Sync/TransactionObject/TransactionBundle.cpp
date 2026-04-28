//------------------------------------------------------------
// Name: TransactionBundle.cpp
//
// Description: TransactionBundle class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Sync/TransactionObject/TransactionBundle.h"

#include "Base/Logger.h"
#include "Base/Uuid.h"
#include "Cloud/Model/CloudBundle.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudObject.h"
#include "Sync/TransactionObject/TransactionJob.h"
#include "Sync/TransactionObject/TransactionObject.h"
#include <memory>
#include <variant>

namespace Hexagon::Orion::Sync
{
	TransactionBundle::TransactionBundle(Params &&params)
		: TransactionObject({
			.localObject = std::move(params.localObject),
			.cloudObject = std::move(params.cloudObject),
			.relevantObject = std::move(params.relevantObject),
			.action = params.action,
			.freshness = params.freshness,
			.objectWasAddedToCloudTransaction = params.objectWasAddedToCloudTransaction
		})
	{}

	TransactionBundle::Ptr TransactionBundle::Create(Params &&params)
	{
		if (!params.relevantObject)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[TransactionBundle] Relevant object must be always set");
			return nullptr;
		}
		
		if (params.localObject && params.localObject->IsDeleted())
		{
			params.action = TransactionObjectAction::Remove;
		}

		auto transactionObject = Ptr(new TransactionBundle(std::move(params)));

		transactionObject->ChangeRelevantObject(
			[](Cloud::Model::CloudBundle &relevantBundle)
			{
				relevantBundle.ClearSetups();
				relevantBundle.SetParentJobId(Base::Uuid::Null());
			},
			PolicyNoSave
		);

		return transactionObject;
	}

	void TransactionBundle::AttachToParent(TransactionObject::Ptr parentObject, ChangesSavePolicy savePolicy)
	{
		TransactionObject::AttachToParent(parentObject, savePolicy);

		if (auto parentJob = std::dynamic_pointer_cast<TransactionJob>(parentObject))
		{
			ChangeRelevantObject([&](Cloud::Model::CloudBundle &bundle) {
				bundle.SetParentJobId(parentJob->GetRelevantObject().GetLocalId());
			}, savePolicy);
			parentJob->ChangeRelevantObject([&](Cloud::Model::CloudJob &job) {
				job.AddBundle(GetRelevantObject().GetLocalId());
			}, savePolicy);
		}
	}

	void TransactionBundle::DetachFromParent(ChangesSavePolicy savePolicy)
	{
		if (auto parent = GetParent())
		{
			if (auto parentJob = std::dynamic_pointer_cast<TransactionJob>(parent))
			{
				parentJob->ChangeRelevantObject([&](Cloud::Model::CloudJob &job) {
					job.RemoveBundle(GetRelevantObject().GetLocalId());
				}, savePolicy);
				ChangeRelevantObject([](Cloud::Model::CloudBundle &bundle) {
					bundle.SetParentJobId({});
				}, savePolicy);
			}
		}

		TransactionObject::DetachFromParent(savePolicy);
	}

	Cloud::Model::CloudBundle::CPtr TransactionBundle::GetLocalObject() const
	{
		return std::static_pointer_cast<Cloud::Model::CloudBundle>(m_localSyncObject);
	}

	Cloud::Model::CloudBundle::CPtr TransactionBundle::GetOrLoadCloudObject() 
	{
		return std::static_pointer_cast<const Cloud::Model::CloudBundle>(TransactionObject::GetOrLoadCloudObject());
	}

	Cloud::Model::CloudBundle::CPtr TransactionBundle::GetCloudObjectIfLoaded() const 
	{
		return std::static_pointer_cast<const Cloud::Model::CloudBundle>(TransactionObject::GetCloudObjectIfLoaded());
	}

	const Cloud::Model::CloudBundle &TransactionBundle::GetRelevantObject() const
	{
		return static_cast<const Cloud::Model::CloudBundle &>(*m_relevantSyncObject);
	}

	void TransactionBundle::ChangeRelevantObject(const std::function<void(Cloud::Model::CloudBundle &)> &func, ChangesSavePolicy savePolicy)
	{
		func(static_cast<Cloud::Model::CloudBundle &>(*m_relevantSyncObject));
		if (const auto action = SavePolicyToAction(savePolicy))
		{
			SetTransactionAction(*action);
		}
	}

	Cloud::Model::CloudObject::CPtr TransactionBundle::GetOrLoadCloudObjectInternal()
	{
		if (IsCloudObjectNotSet())
		{
			return nullptr;
		}
		else if (const auto *cloudId = std::get_if<Base::Uuid>(&m_cloudSyncObject))
		{
			const auto cloudObject = Cloud::Model::CloudBundle::Load(*cloudId);
			m_cloudSyncObject = cloudObject;
			return cloudObject;
		}
		else if (const auto *cloudObject = std::get_if<Cloud::Model::CloudObject::Ptr>(&m_cloudSyncObject))
		{
			return std::static_pointer_cast<Cloud::Model::CloudBundle>(*cloudObject);
		}

		[[unlikely]]
		return nullptr;
	}
} // namespace Hexagon::Orion::Sync
