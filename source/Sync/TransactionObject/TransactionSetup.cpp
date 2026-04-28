//------------------------------------------------------------
// Name: TransactionSetup.cpp
//
// Description: TransactionSetup class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Sync/TransactionObject/TransactionSetup.h"

#include "Base/Uuid.h"
#include "Cloud/Model/CloudBundle.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudSetup.h"
#include "Sync/TransactionObject/TransactionBundle.h"
#include "Sync/TransactionObject/TransactionJob.h"
#include "Sync/TransactionObject/TransactionObject.h"
#include <memory>
#include <variant>

namespace Hexagon::Orion::Sync
{
	TransactionSetup::TransactionSetup(Params &&params)
		: TransactionObject({
			.localObject = std::move(params.localObject),
			.cloudObject = std::move(params.cloudObject),
			.relevantObject = std::move(params.relevantObject),
			.action = params.action,
			.freshness = params.freshness,
			.objectWasAddedToCloudTransaction = params.objectWasAddedToCloudTransaction
		})
	{}

	TransactionSetup::Ptr TransactionSetup::Create(Params &&params)
	{
		if (!params.relevantObject)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[TransactionSetup] Relevant object must be always set");
			return nullptr;
		}

		if (params.localObject && params.localObject->IsDeleted())
		{
			params.action = TransactionObjectAction::Remove;
		}

		auto transactionObject = Ptr(new TransactionSetup(std::move(params)));

		transactionObject->ChangeRelevantObject(
			[](Cloud::Model::CloudSetup &relevantSetup)
			{
				relevantSetup.ClearScans();
				relevantSetup.SetParentBundleId(Base::Uuid::Null());
				relevantSetup.SetParentJobId(Base::Uuid::Null());
			},
			PolicyNoSave
		);

		return transactionObject;
	}

	void TransactionSetup::AttachToParent(TransactionObject::Ptr parentObject, ChangesSavePolicy savePolicy)
	{
		TransactionObject::AttachToParent(parentObject, savePolicy);

		if (auto parentBundle = std::dynamic_pointer_cast<TransactionBundle>(parentObject))
		{
			ChangeRelevantObject([&](Cloud::Model::CloudSetup &setup) {
				setup.SetParentBundleId(parentBundle->GetRelevantObject().GetLocalId());
				setup.SetParentJobId(parentBundle->GetRelevantObject().GetParentJobId());
			}, savePolicy);

			parentBundle->ChangeRelevantObject([&](Cloud::Model::CloudBundle &bundle) {
				bundle.AddSetup(GetRelevantObject().GetLocalId());
			}, savePolicy);

			const auto parentJob = std::dynamic_pointer_cast<TransactionJob>(parentBundle->GetParent());
			if (parentJob)
			{
				parentJob->ChangeRelevantObject([&](Cloud::Model::CloudJob &job) {
					job.AddSetup(GetRelevantObject().GetLocalId());
				}, savePolicy);
			}
		}
		else if (auto parentJob = std::dynamic_pointer_cast<TransactionJob>(parentObject))
		{
			ChangeRelevantObject([&](Cloud::Model::CloudSetup &setup) {
				setup.SetParentJobId(parentJob->GetRelevantObject().GetLocalId());
			}, savePolicy);

			parentJob->ChangeRelevantObject([&](Cloud::Model::CloudJob &job) {
				job.AddSetup(GetRelevantObject().GetLocalId());
			}, savePolicy);
		}
	}

	void TransactionSetup::DetachFromParent(ChangesSavePolicy savePolicy)
	{
		if (const auto parentBundle = std::dynamic_pointer_cast<TransactionBundle>(GetParent()))
		{
			ChangeRelevantObject(
				[](Cloud::Model::CloudSetup &setup)
				{
					setup.SetParentBundleId(Base::Uuid::Null());
					setup.SetParentJobId(Base::Uuid::Null());
				},
				savePolicy
			);

			parentBundle->ChangeRelevantObject([&](Cloud::Model::CloudBundle &bundle) { 
				bundle.RemoveSetup(GetRelevantObject().GetLocalId()); 
			}, savePolicy);

			const auto parentJob = std::dynamic_pointer_cast<TransactionJob>(parentBundle->GetParent());
			if (parentJob)
			{
				parentJob->ChangeRelevantObject([&](Cloud::Model::CloudJob &job) { 
					job.RemoveSetup(GetRelevantObject().GetLocalId()); 
				}, savePolicy);
			}
		}
		else if (auto parentJob = std::dynamic_pointer_cast<TransactionJob>(GetParent()))
		{
			ChangeRelevantObject([](Cloud::Model::CloudSetup &setup) { 
				setup.SetParentJobId(Base::Uuid::Null()); 
			}, savePolicy);

			parentJob->ChangeRelevantObject([&](Cloud::Model::CloudJob &job) { 
				job.RemoveSetup(GetRelevantObject().GetLocalId()); 
			}, savePolicy);
		}

		TransactionObject::DetachFromParent(savePolicy);
	}

	Cloud::Model::CloudSetup::CPtr TransactionSetup::GetLocalObject() const
	{
		return std::static_pointer_cast<Cloud::Model::CloudSetup>(m_localSyncObject);
	}

	Cloud::Model::CloudSetup::CPtr TransactionSetup::GetOrLoadCloudObject() 
	{
		return std::static_pointer_cast<const Cloud::Model::CloudSetup>(TransactionObject::GetOrLoadCloudObject());
	}

	Cloud::Model::CloudSetup::CPtr TransactionSetup::GetCloudObjectIfLoaded() const 
	{
		return std::static_pointer_cast<const Cloud::Model::CloudSetup>(TransactionObject::GetCloudObjectIfLoaded());
	}

	const Cloud::Model::CloudSetup &TransactionSetup::GetRelevantObject() const
	{
		return static_cast<const Cloud::Model::CloudSetup &>(*m_relevantSyncObject);
	}

	void TransactionSetup::ChangeRelevantObject(const std::function<void(Cloud::Model::CloudSetup &)> &func, ChangesSavePolicy savePolicy)
	{
		func(static_cast<Cloud::Model::CloudSetup &>(*m_relevantSyncObject));
		if (const auto action = SavePolicyToAction(savePolicy))
		{
			SetTransactionAction(*action);
		}
	}

	Cloud::Model::CloudObject::CPtr TransactionSetup::GetOrLoadCloudObjectInternal()
	{
		if (IsCloudObjectNotSet())
		{
			return nullptr;
		}
		else if (const auto *cloudId = std::get_if<Base::Uuid>(&m_cloudSyncObject))
		{
			const auto cloudObject = Cloud::Model::CloudSetup::Load(*cloudId);
			m_cloudSyncObject = cloudObject;
			return cloudObject;
		}
		else if (const auto *cloudObject = std::get_if<Cloud::Model::CloudObject::Ptr>(&m_cloudSyncObject))
		{
			return std::static_pointer_cast<Cloud::Model::CloudSetup>(*cloudObject);
		}

		[[unlikely]]
		return nullptr;
	}
} // namespace Hexagon::Orion::Sync
