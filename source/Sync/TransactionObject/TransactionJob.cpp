//------------------------------------------------------------
// Name: TransactionJob.cpp
//
// Description: TransactionJob class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Sync/TransactionObject/TransactionJob.h"

#include "Base/Uuid.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudObject.h"
#include "Sync/TransactionObject/TransactionObject.h"
#include <memory>
#include <variant>

namespace Hexagon::Orion::Sync
{
	TransactionJob::TransactionJob(Params &&params)
		: TransactionObject({
			.localObject = std::move(params.localObject),
			.cloudObject = std::move(params.cloudObject),
			.relevantObject = std::move(params.relevantObject),
			.action = params.action,
			.freshness = params.freshness,
			.objectWasAddedToCloudTransaction = params.objectWasAddedToCloudTransaction
		})
	{}

	TransactionJob::Ptr TransactionJob::Create(Params &&params)
	{
		if (!params.relevantObject)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[TransactionJob] Relevant object must be always set");
			return nullptr;
		}

		if (params.localObject && params.localObject->IsDeleted())
		{
			params.action = TransactionObjectAction::Remove;
		}

		auto transactionObject = Ptr(new TransactionJob(std::move(params)));

		transactionObject->ChangeRelevantObject(
			[](Cloud::Model::CloudJob &relevantJob)
			{
				relevantJob.ClearBundles();
				relevantJob.ClearSetups();
			},
			PolicyNoSave
		);

		return transactionObject;
	}

	Cloud::Model::CloudJob::CPtr TransactionJob::GetLocalObject() const
	{
		return std::static_pointer_cast<Cloud::Model::CloudJob>(m_localSyncObject);
	}

	Cloud::Model::CloudJob::CPtr TransactionJob::GetOrLoadCloudObject() 
	{
		return std::static_pointer_cast<const Cloud::Model::CloudJob>(TransactionObject::GetOrLoadCloudObject());
	}

	Cloud::Model::CloudJob::CPtr TransactionJob::GetCloudObjectIfLoaded() const 
	{
		return std::static_pointer_cast<const Cloud::Model::CloudJob>(TransactionObject::GetCloudObjectIfLoaded());
	}

	Cloud::Model::CloudObject::CPtr TransactionJob::GetOrLoadCloudObjectInternal()
	{
		if (IsCloudObjectNotSet())
		{
			return nullptr;
		}
		else if (const auto *cloudId = std::get_if<Base::Uuid>(&m_cloudSyncObject))
		{
			const auto cloudObject = Cloud::Model::CloudJob::Load(*cloudId);
			m_cloudSyncObject = cloudObject;
			return cloudObject;
		}
		else if (const auto *cloudObject = std::get_if<Cloud::Model::CloudObject::Ptr>(&m_cloudSyncObject))
		{
			return std::static_pointer_cast<Cloud::Model::CloudJob>(*cloudObject);
		}

		[[unlikely]]
		return nullptr;
	}

	const Cloud::Model::CloudJob &TransactionJob::GetRelevantObject() const
	{
		return static_cast<const Cloud::Model::CloudJob &>(*m_relevantSyncObject);
	}

	void TransactionJob::ChangeRelevantObject(const std::function<void(Cloud::Model::CloudJob &)> &func, ChangesSavePolicy savePolicy)
	{
		func(static_cast<Cloud::Model::CloudJob &>(*m_relevantSyncObject));
		if (const auto action = SavePolicyToAction(savePolicy))
		{
			SetTransactionAction(*action);
		}
	}

} // namespace Hexagon::Orion::Sync
