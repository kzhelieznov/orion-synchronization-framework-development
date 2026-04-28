//------------------------------------------------------------
// Name: TransactionScan.h
//
// Description: Header for TransactionScan class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_TRANSACTION_SCAN_H__
#define __HEXAGON_ORION_SYNC_TRANSACTION_SCAN_H__

#include "Cloud/Model/CloudScan.h"
#include "Sync/TransactionObject/TransactionObject.h"

#include <functional>

namespace Hexagon::Orion::Sync
{
	class TransactionScan final : public TransactionObject
	{
	public:
		using Ptr = std::shared_ptr<TransactionScan>;

		struct Params
		{
			Cloud::Model::CloudScan::Ptr localObject;
			LoadableCloudObjectType cloudObject;
			Cloud::Model::CloudScan::Ptr relevantObject;
			TransactionObjectAction action;
			TransactionObjectFreshness freshness;
			bool objectWasAddedToCloudTransaction;
		};

		static Ptr Create(Params &&params);

		void AttachToParent(TransactionObject::Ptr parentObject, ChangesSavePolicy savePolicy = PolicySave) override;
		void DetachFromParent(ChangesSavePolicy savePolicy = PolicySave) override;

		[[nodiscard]] Cloud::Model::CloudScan::CPtr GetLocalObject() const;
		[[nodiscard]] Cloud::Model::CloudScan::CPtr GetOrLoadCloudObject();
		[[nodiscard]] Cloud::Model::CloudScan::CPtr GetCloudObjectIfLoaded() const;
		[[nodiscard]] const Cloud::Model::CloudScan &GetRelevantObject() const;

		void ChangeRelevantObject(const std::function<void(Cloud::Model::CloudScan &)> &func, ChangesSavePolicy savePolicy = PolicySave);

	protected:
		Cloud::Model::CloudObject::CPtr GetOrLoadCloudObjectInternal() override;

	private:
		explicit TransactionScan(Params &&params);
	};
}

#endif // __HEXAGON_ORION_SYNC_TRANSACTION_SCAN_H__
