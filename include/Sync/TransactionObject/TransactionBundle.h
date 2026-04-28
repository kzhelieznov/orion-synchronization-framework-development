//------------------------------------------------------------
// Name: TransactionBundle.h
//
// Description: Header for TransactionBundle class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_TRANSACTION_BUNDLE_H__
#define __HEXAGON_ORION_SYNC_TRANSACTION_BUNDLE_H__

#include "Cloud/Model/CloudBundle.h"
#include "Sync/TransactionObject/TransactionObject.h"

#include <functional>

namespace Hexagon::Orion::Sync
{
	class TransactionBundle final : public TransactionObject
	{
	public:
		using Ptr = std::shared_ptr<TransactionBundle>;

		struct Params
		{
			Cloud::Model::CloudBundle::Ptr localObject;
			LoadableCloudObjectType cloudObject;
			Cloud::Model::CloudBundle::Ptr relevantObject;
			TransactionObjectAction action;
			TransactionObjectFreshness freshness;
			bool objectWasAddedToCloudTransaction;
		};

		static Ptr Create(Params &&params);

		void AttachToParent(TransactionObject::Ptr parentObject, ChangesSavePolicy savePolicy = PolicySave) override;
		void DetachFromParent(ChangesSavePolicy savePolicy = PolicySave) override;

		[[nodiscard]] Cloud::Model::CloudBundle::CPtr GetLocalObject() const;
		[[nodiscard]] Cloud::Model::CloudBundle::CPtr GetOrLoadCloudObject();
		[[nodiscard]] Cloud::Model::CloudBundle::CPtr GetCloudObjectIfLoaded() const;
		[[nodiscard]] const Cloud::Model::CloudBundle &GetRelevantObject() const;

		void ChangeRelevantObject(const std::function<void(Cloud::Model::CloudBundle &)> &func, ChangesSavePolicy savePolicy = PolicySave);

	protected:
		Cloud::Model::CloudObject::CPtr GetOrLoadCloudObjectInternal() override;

	private:
		explicit TransactionBundle(Params &&params);
	};
}

#endif // __HEXAGON_ORION_SYNC_TRANSACTION_BUNDLE_H__
