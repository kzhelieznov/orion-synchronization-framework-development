//------------------------------------------------------------
// Name: SyncSettings.h
//
// Description: Header for SyncSettings class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_SYNC_SETTINGS_H__
#define __HEXAGON_ORION_SYNC_SYNC_SETTINGS_H__

#include <memory>

namespace Hexagon::Orion::Sync
{
	class SyncSettings
	{
	public:
		using Ptr = std::shared_ptr<SyncSettings>;

		~SyncSettings();
		static Ptr Create();

		bool GetSyncLwpo() const;
		bool GetSyncRaw() const;
		bool GetSyncHspc() const;
		bool GetSyncE57() const;

		void SetSyncLwpo(bool syncLwpo);
		void SetSyncRaw(bool syncRaw);
		void SetSyncHspc(bool syncHspc);
		void SetSyncE57(bool syncE57);

	private:
		SyncSettings();

		SyncSettings(const SyncSettings &) = delete;
		SyncSettings &operator=(const SyncSettings &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_SYNC_SETTINGS_H__
