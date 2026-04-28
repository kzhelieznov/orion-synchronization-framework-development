//------------------------------------------------------------
// Name: TransactionSetup.h
//
// Description: Header for TransactionSetup class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_TRANSACTION_SETUP_H__
#define __HEXAGON_ORION_SYNC_TRANSACTION_SETUP_H__

#include "Cloud/Model/CloudSetup.h"
#include "Sync/TransactionObject/TransactionObject.h"

#include <functional>

namespace Hexagon::Orion::Sync
{
	class TransactionSetup final : public TransactionObject
	{
	public:
		using Ptr = std::shared_ptr<TransactionSetup>;

		struct Params
		{
			Cloud::Model::CloudSetup::Ptr localObject;
			LoadableCloudObjectType cloudObject;
			Cloud::Model::CloudSetup::Ptr relevantObject;
			TransactionObjectAction action;
			TransactionObjectFreshness freshness;
			bool objectWasAddedToCloudTransaction;
		};

		static Ptr Create(Params &&params);

		void AttachToParent(TransactionObject::Ptr parentObject, ChangesSavePolicy savePolicy = PolicySave) override;
		void DetachFromParent(ChangesSavePolicy savePolicy = PolicySave) override;

		[[nodiscard]] Cloud::Model::CloudSetup::CPtr GetLocalObject() const;
		[[nodiscard]] Cloud::Model::CloudSetup::CPtr GetOrLoadCloudObject();
		[[nodiscard]] Cloud::Model::CloudSetup::CPtr GetCloudObjectIfLoaded() const;
		[[nodiscard]] const Cloud::Model::CloudSetup &GetRelevantObject() const;

		void ChangeRelevantObject(const std::function<void(Cloud::Model::CloudSetup &)> &func, ChangesSavePolicy savePolicy = PolicySave);

	protected:
		Cloud::Model::CloudObject::CPtr GetOrLoadCloudObjectInternal() override;

	private:
		explicit TransactionSetup(Params &&params);
	};
}

#endif // __HEXAGON_ORION_SYNC_TRANSACTION_SETUP_H__
