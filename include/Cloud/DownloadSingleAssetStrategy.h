//------------------------------------------------------------
// Name: DownloadSingleAssetStrategy.h
//
// Description: Header for DownloadSingleAssetStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_DOWNLOAD_SINGLE_ASSET_STRATEGY_H__
#define __HEXAGON_ORION_CLOUD_DOWNLOAD_SINGLE_ASSET_STRATEGY_H__

#include "Base/Uuid.h"
#include "IDownloadStrategy.h"

#include <filesystem>
#include <memory>
#include <vector>

namespace Hexagon::Orion::Cloud
{
	class DownloadSingleAssetStrategy : public IDownloadStrategy
	{
	public:
		using Ptr = std::shared_ptr<DownloadSingleAssetStrategy>;
		~DownloadSingleAssetStrategy();

		static Ptr Create();

		void Download(const Base::Uuid &folderId,
			      const Base::Uuid &groupedAssetId,
			      const std::set<Base::Uuid> &subfileIds,
			      const std::filesystem::path &destination,
			      CSL::IProgress &progress) override;

	private:
		DownloadSingleAssetStrategy();
		DownloadSingleAssetStrategy(const DownloadSingleAssetStrategy&) = delete;
		DownloadSingleAssetStrategy &operator=(const DownloadSingleAssetStrategy&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_DOWNLOAD_SINGLE_ASSET_STRATEGY_H__
