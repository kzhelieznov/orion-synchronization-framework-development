//------------------------------------------------------------
// Name: ThumbnailUploadTask.h
//
// Description: Header for ThumbnailUploadTask class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_THUMBNAIL_UPLOAD_TASK_H__
#define __HEXAGON_ORION_SYNC_THUMBNAIL_UPLOAD_TASK_H__

#include "Base/Uuid.h"
#include "SyncTask.h"
#include <filesystem>
#include <memory>

namespace Hexagon::Orion::Sync
{
	class ThumbnailUploadTask : public SyncTask
	{
	public:
		using Ptr = std::shared_ptr<ThumbnailUploadTask>;

		~ThumbnailUploadTask() override;

		static Ptr Create(const Base::Uuid &relatedObjectId,
				  const Base::Uuid &assetFolderId,
				  const Base::Uuid &ownerRemoteId,
				  const std::filesystem::path thumbnailPath,
				  int priority);

		// Override methods from Task
		void Execute() override;
		void Cancel() override;
		void Pause() override;
		void Resume() override;

	private:
		ThumbnailUploadTask(const Base::Uuid &relatedObjectId,
				    const Base::Uuid &assetFolderId,
				    const Base::Uuid &ownerRemoteId,
				    const std::filesystem::path thumbnailPath,
				    int priority);
		ThumbnailUploadTask(const ThumbnailUploadTask &) = delete;
		ThumbnailUploadTask &operator=(const ThumbnailUploadTask &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_THUMBNAIL_UPLOAD_TASK_H__
