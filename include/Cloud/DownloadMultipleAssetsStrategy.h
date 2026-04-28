//------------------------------------------------------------
// Name: DownloadMultipleAssetsStrategy.h
//
// Description: Header for DownloadMultipleAssetsStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_DOWNLOAD_MULTIPLE_ASSETS_STRATEGY_H__
#define __HEXAGON_ORION_CLOUD_DOWNLOAD_MULTIPLE_ASSETS_STRATEGY_H__

#include "Base/Uuid.h"
#include "IDownloadStrategy.h"

#include <filesystem>
#include <memory>
#include <vector>

namespace Hexagon::Orion::Cloud
{
	class DownloadMultipleAssetsStrategy : public IDownloadStrategy
	{
	public:
		using Ptr = std::shared_ptr<DownloadMultipleAssetsStrategy>;
		~DownloadMultipleAssetsStrategy();

		static Ptr Create();

		void Download(const Base::Uuid &folderId,
			      const Base::Uuid &groupedAssetId,
			      const std::set<Base::Uuid> &subfileIds,
			      const std::filesystem::path &destination,
			      CSL::IProgress &progress) override;

	private:
		DownloadMultipleAssetsStrategy();
		DownloadMultipleAssetsStrategy(const DownloadMultipleAssetsStrategy&) = delete;
		DownloadMultipleAssetsStrategy &operator=(const DownloadMultipleAssetsStrategy&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_DOWNLOAD_MULTIPLE_ASSETS_STRATEGY_H__
