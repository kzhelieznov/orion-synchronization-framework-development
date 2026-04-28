//------------------------------------------------------------
// Name: DownloadDelegate.h
//
// Description: Header for DownloadDelegate class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_DOWNLOAD_DELEGATE_H__
#define __HEXAGON_ORION_CLOUD_DOWNLOAD_DELEGATE_H__

#include "Base/Uuid.h"
#include "Event/Event.h"
#include "IDownloadStrategy.h"

#include <filesystem>
#include <memory>
#include <span>

namespace Hexagon::Orion::Cloud
{
	class DownloadDelegate
	{
	public:
		using Ptr = std::shared_ptr<DownloadDelegate>;
		using DownloadedFileData = std::tuple<std::string, Base::Uuid, Base::Uuid>;
		~DownloadDelegate();

		static Ptr Create(IDownloadStrategy::Ptr downloadStrategy,
				  const Base::Uuid &folderId,
				  const Base::Uuid &groupedAssetId,
				  std::span<const Base::Uuid> subfileIds,
				  const std::filesystem::path &destination);
		void Start();
		void Cancel();
		bool HasError() const;

		Event::Event<DownloadDelegate, void(std::vector<DownloadedFileData> &&)> DownloadCompleted;
		Event::Event<DownloadDelegate, void(std::string)> DownloadError;
		Event::Event<DownloadDelegate, void(void)> DownloadStarted;
		Event::Event<DownloadDelegate, void(void)> DownloadCanceled;
	private:
		DownloadDelegate(IDownloadStrategy::Ptr downloadStrategy,
				 const Base::Uuid &folderId,
				 const Base::Uuid &groupedAssetId,
				 std::span<const Base::Uuid> subfileIds,
				 const std::filesystem::path &destination);
		DownloadDelegate(const DownloadDelegate&) = delete;
		DownloadDelegate &operator=(const DownloadDelegate&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_DOWNLOAD_DELEGATE_H__
