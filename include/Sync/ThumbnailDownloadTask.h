//------------------------------------------------------------
// Name: ThumbnailDownloadTask.h
//
// Description: Header for ThumbnailDownloadTask class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_THUMBNAIL_DOWNLOAD_TASK_H__
#define __HEXAGON_ORION_SYNC_THUMBNAIL_DOWNLOAD_TASK_H__

#include "Base/Uuid.h"
#include "SyncTask.h"
#include <filesystem>
#include <memory>

namespace Hexagon::Orion::Sync
{
	class ThumbnailDownloadTask : public SyncTask
	{
	public:
		using Ptr = std::shared_ptr<ThumbnailDownloadTask>;

		~ThumbnailDownloadTask() override;

		static Ptr Create(const Base::Uuid &relatedObjectId,
				  const Base::Uuid &assetFolderId,
				  const Base::Uuid &thumbnailId,
				  const Base::Uuid &ownerRemoteId,
				  const std::filesystem::path &destination,
				  int priority);

		// Override methods from Task
		void Execute() override;
		void Cancel() override;
		void Pause() override;
		void Resume() override;

	private:
		ThumbnailDownloadTask(const Base::Uuid &relatedObjectId,
				 const Base::Uuid &assetFolderId,
				 const Base::Uuid &thumbnailId,
				 const Base::Uuid &ownerRemoteId,
				 const std::filesystem::path &destination,
				 int priority);
		ThumbnailDownloadTask(const ThumbnailDownloadTask &) = delete;
		ThumbnailDownloadTask &operator=(const ThumbnailDownloadTask &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_THUMBNAIL_DOWNLOAD_TASK_H__
