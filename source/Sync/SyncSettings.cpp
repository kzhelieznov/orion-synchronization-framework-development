//------------------------------------------------------------
// Name: SyncSettings.cpp
//
// Description: Implementation of SyncSettings class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Sync/SyncSettings.h"

namespace Hexagon::Orion::Sync
{

	struct SyncSettings::Impl
	{
		Impl()
		{
		}

		bool GetSyncLwpo() const
		{
			return m_syncLwpo;
		}

		bool GetSyncRaw() const
		{
			return m_syncRaw;
		}

		bool GetSyncHspc() const
		{
			return m_syncHspc;
		}

		bool GetSyncE57() const
		{
			return m_syncE57;
		}

		void SetSyncLwpo(bool syncLwpo)
		{
			m_syncLwpo = syncLwpo;
		}

		void SetSyncRaw(bool syncRaw)
		{
			m_syncRaw = syncRaw;
		}

		void SetSyncHspc(bool syncHspc)
		{
			m_syncHspc = syncHspc;
		}

		void SetSyncE57(bool syncE57)
		{
			m_syncE57 = syncE57;
		}

	private:
		bool m_syncLwpo = true;
		bool m_syncRaw = false;
		bool m_syncHspc = false;
		bool m_syncE57 = false;
	};

	SyncSettings::SyncSettings(): m_pImpl(std::make_unique<Impl>())
	{
	}

	SyncSettings::~SyncSettings() = default;

	SyncSettings::Ptr SyncSettings::Create()
	{
		return Ptr(new SyncSettings());
	}

	bool SyncSettings::GetSyncLwpo() const
	{
		return m_pImpl->GetSyncLwpo();
	}

	bool SyncSettings::GetSyncRaw() const
	{
		return m_pImpl->GetSyncRaw();
	}

	bool SyncSettings::GetSyncHspc() const
	{
		return m_pImpl->GetSyncHspc();
	}

	bool SyncSettings::GetSyncE57() const
	{
		return m_pImpl->GetSyncE57();
	}

	void SyncSettings::SetSyncLwpo(bool syncLwpo)
	{
		m_pImpl->SetSyncLwpo(syncLwpo);
	}

	void SyncSettings::SetSyncRaw(bool syncRaw)
	{
		m_pImpl->SetSyncRaw(syncRaw);
	}

	void SyncSettings::SetSyncHspc(bool syncHspc)
	{
		m_pImpl->SetSyncHspc(syncHspc);
	}

	void SyncSettings::SetSyncE57(bool syncE57)
	{
		m_pImpl->SetSyncE57(syncE57);
	}
}
