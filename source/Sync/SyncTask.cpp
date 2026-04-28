//------------------------------------------------------------
// Name: SyncTask.cpp
//
// Description: Implementation of SyncTask class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Sync/SyncTask.h"
#include "Base/TaskPool.h"

namespace Hexagon::Orion::Sync
{

	struct SyncTask::Impl
	{
		Impl(SyncTask &owner,
		     const Base::Uuid &relatedObjectId)
			: m_owner(owner)
			, m_relatedObjectId(relatedObjectId)
		{

		}

		~Impl()
		{
			if (m_postMortemCallback)
			{
				m_postMortemCallback(m_relatedObjectId);
			}
		}

		const Base::Uuid &GetRelatedObjectId() const
		{
			return m_relatedObjectId;
		}

		void SetPostMortemCallback(std::function<void(const Base::Uuid &)> postMortemCallback)
		{
			m_postMortemCallback = postMortemCallback;
		}

	private:
		SyncTask &m_owner;
		Base::Uuid m_relatedObjectId;
		std::function<void(const Base::Uuid &)> m_postMortemCallback;
	};

	SyncTask::SyncTask(const Base::Uuid &relatedObjectId, int priority)
		: Base::Task(priority)
		, m_pImpl(std::make_unique<Impl>(*this, relatedObjectId))
	{
	}

	SyncTask::~SyncTask() = default;

	const Base::Uuid &SyncTask::GetRelatedObjectId() const
	{
		return m_pImpl->GetRelatedObjectId();
	}

	void SyncTask::SetPostMortemCallback(std::function<void(const Base::Uuid &)> postMortemCallback)
	{
		m_pImpl->SetPostMortemCallback(postMortemCallback);
	}
}
