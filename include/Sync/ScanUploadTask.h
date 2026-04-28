//------------------------------------------------------------
// Name: ScanUploadTask.h
//
// Description: Header for ScanUploadTask class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_SCAN_UPLOAD_TASK_H__
#define __HEXAGON_ORION_SYNC_SCAN_UPLOAD_TASK_H__

#include "Base/Uuid.h"
#include "ScanPointCloudType.h"
#include "SyncTask.h"
#include <filesystem>
#include <memory>

namespace Hexagon::Orion::Sync
{
	class ScanUploadTask : public SyncTask
	{
	public:
		using Ptr = std::shared_ptr<ScanUploadTask>;

		~ScanUploadTask() override;

		static Ptr Create(const Base::Uuid &relatedObjectId,
				  const Base::Uuid &assetFolderId,
				  const Base::Uuid &assetId,
				  const std::vector<std::filesystem::path> &&files,
				  ScanPointCloudType pointCloudType,
				  int priority);

		// Override methods from Task
		void Execute() override;
		void Cancel() override;
		void Pause() override;
		void Resume() override;

	private:
		ScanUploadTask(const Base::Uuid &relatedObjectId,
			       const Base::Uuid &assetFolderId,
			       const Base::Uuid &assetId,
			       const std::vector<std::filesystem::path> &&files,
			       ScanPointCloudType pointCloudType,
			       int priority);
		ScanUploadTask(const ScanUploadTask &) = delete;
		ScanUploadTask &operator=(const ScanUploadTask &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_SCAN_UPLOAD_TASK_H__
