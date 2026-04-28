//------------------------------------------------------------
// Name: TransactionJob.h
//
// Description: Header for TransactionJob class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_TRANSACTION_JOB_H__
#define __HEXAGON_ORION_SYNC_TRANSACTION_JOB_H__

#include "Cloud/Model/CloudJob.h"
#include "Sync/TransactionObject/TransactionObject.h"

#include <functional>

namespace Hexagon::Orion::Sync
{
	class TransactionJob final : public TransactionObject
	{
	public:
		using Ptr = std::shared_ptr<TransactionJob>;

		struct Params
		{
			Cloud::Model::CloudJob::Ptr localObject;
			LoadableCloudObjectType cloudObject;
			Cloud::Model::CloudJob::Ptr relevantObject;
			TransactionObjectAction action;
			TransactionObjectFreshness freshness;
			bool objectWasAddedToCloudTransaction;
		};

		static Ptr Create(Params &&params);

		[[nodiscard]] Cloud::Model::CloudJob::CPtr GetLocalObject() const;
		[[nodiscard]] Cloud::Model::CloudJob::CPtr GetOrLoadCloudObject();
		[[nodiscard]] Cloud::Model::CloudJob::CPtr GetCloudObjectIfLoaded() const;
		[[nodiscard]] const Cloud::Model::CloudJob &GetRelevantObject() const;

		void ChangeRelevantObject(const std::function<void(Cloud::Model::CloudJob &)> &func, ChangesSavePolicy savePolicy = PolicySave);

	protected:
		Cloud::Model::CloudObject::CPtr GetOrLoadCloudObjectInternal() override;

	private:
		explicit TransactionJob(Params &&params);
	};
}

#endif // __HEXAGON_ORION_SYNC_TRANSACTION_JOB_H__
