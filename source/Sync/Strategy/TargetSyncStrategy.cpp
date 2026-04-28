//------------------------------------------------------------
// Name: TargetSyncStrategy.cpp
//
// Description: TargetSyncStrategy class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Sync/Strategy/TargetSyncStrategy.h"

#include "Base/Uuid.h"

#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudSetup.h"

#include "Sync/SyncTransaction.h"
#include "Sync/TransactionObject/TransactionJob.h"
#include "Sync/TransactionObject/TransactionSetup.h"

namespace Hexagon::Orion::Sync
{
	struct TargetSyncStrategy::Impl
	{
		Impl(TransactionSetup::Ptr transactionSetup)
			: m_transactionSetup(transactionSetup)
		{
		}

		std::optional<std::unordered_map<Base::Uuid, Cloud::Model::TargetData>>
		SyncTargetControlPoints(const Cloud::Model::CloudJob &job, const Cloud::Model::CloudSetup &setup)
		{
			const auto &controlPoints = job.GetControlPoints();

			bool isTargetUpdated = false;
			auto targets = setup.GetTargets();

			for (auto &[targetId, targetData] : targets)
			{
				if (targetData.m_controlPointId.IsNull())
				{
					continue;
				}

				const auto it = std::find_if(
					controlPoints.begin(),
					controlPoints.end(),
					[&targetData](const auto &controlPoint)
					{
						return controlPoint.m_id == targetData.m_controlPointId;
					}
				);

				if (it == controlPoints.end())
				{
					targetData.m_controlPointId = Base::Uuid::Null();
					isTargetUpdated = true;
				}
			}

			return isTargetUpdated
				? std::make_optional(targets)
				: std::nullopt;
		}

		void Sync(SyncTransaction &transaction, const SyncSettings &settings)
		{
			auto parentTransactionJob = std::dynamic_pointer_cast<TransactionJob>(m_transactionSetup->GetParent());
			if (!parentTransactionJob)
			{
				return;
			}

			auto newTargets = SyncTargetControlPoints(
				parentTransactionJob->GetRelevantObject(), m_transactionSetup->GetRelevantObject());

			if (newTargets)
			{
				m_transactionSetup->ChangeRelevantObject([newTargets = std::move(newTargets)](Cloud::Model::CloudSetup &relevantSetup) mutable
				{
					relevantSetup.SetTargets(std::move(*newTargets));
				});
			}
		}

	private:

		TransactionSetup::Ptr m_transactionSetup;
	};

	TargetSyncStrategy::TargetSyncStrategy(TransactionSetup::Ptr transactionSetup)
		: m_pImpl(std::make_unique<Impl>(transactionSetup))
	{
	}

	TargetSyncStrategy::~TargetSyncStrategy() = default;

	TargetSyncStrategy::Ptr TargetSyncStrategy::Create(TransactionSetup::Ptr transactionSetup)
	{
		return Ptr(new TargetSyncStrategy(transactionSetup));
	}

	void TargetSyncStrategy::Sync(SyncTransaction &transaction, const SyncSettings &settings)
	{
		m_pImpl->Sync(transaction, settings);
	}
} // namespace Hexagon::Orion::Sync
