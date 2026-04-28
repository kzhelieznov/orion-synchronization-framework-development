//------------------------------------------------------------
// Name: ScanDownloadTask.h
//
// Description: Header for ScanDownloadTask class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_SCAN_DOWNLOAD_TASK_H__
#define __HEXAGON_ORION_SYNC_SCAN_DOWNLOAD_TASK_H__

#include "Base/Uuid.h"
#include "ScanPointCloudType.h"
#include "SyncTask.h"
#include <filesystem>
#include <memory>

namespace Hexagon::Orion::Sync
{
	class ScanDownloadTask : public SyncTask
	{
	public:
		using Ptr = std::shared_ptr<ScanDownloadTask>;

		~ScanDownloadTask() override;

		static Ptr Create(const Base::Uuid &relatedObjectId,
				  const Base::Uuid &assetFolderId,
				  const Base::Uuid &groupedAssetId,
				  const std::vector<Base::Uuid> &fileIds,
				  const std::filesystem::path &destination,
				  ScanPointCloudType containerType,
				  int priority);

		// Override methods from Task
		void Execute() override;
		void Cancel() override;
		void Pause() override;
		void Resume() override;

	private:
		ScanDownloadTask(const Base::Uuid &relatedObjectId,
				 const Base::Uuid &assetFolderId,
				 const Base::Uuid &groupedAssetId,
				 const std::vector<Base::Uuid> &fileIds,
				 const std::filesystem::path &destination,
				 ScanPointCloudType containerType,
				 int priority);
		ScanDownloadTask(const ScanDownloadTask &) = delete;
		ScanDownloadTask &operator=(const ScanDownloadTask &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_SCAN_DOWNLOAD_TASK_H__
