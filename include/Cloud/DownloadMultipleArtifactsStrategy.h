//------------------------------------------------------------
// Name: DownloadMultipleArtifactsStrategy.h
//
// Description: Header for DownloadMultipleArtifactsStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_DOWNLOAD_MULTIPLE_ARTIFACTS_STRATEGY_H__
#define __HEXAGON_ORION_CLOUD_DOWNLOAD_MULTIPLE_ARTIFACTS_STRATEGY_H__

#include "Base/Uuid.h"
#include "IDownloadStrategy.h"

#include <filesystem>
#include <memory>
#include <vector>

namespace Hexagon::Orion::Cloud
{
	class DownloadMultipleArtifactsStrategy : public IDownloadStrategy
	{
	public:
		using Ptr = std::shared_ptr<DownloadMultipleArtifactsStrategy>;
		~DownloadMultipleArtifactsStrategy();

		static Ptr Create(bool autoextract);

		void Download(const Base::Uuid &folderId,
			      const Base::Uuid &groupedAssetId,
			      const std::set<Base::Uuid> &subfileIds,
			      const std::filesystem::path &destination,
			      CSL::IProgress &progress) override;

	private:
		DownloadMultipleArtifactsStrategy(bool autoextract);
		DownloadMultipleArtifactsStrategy(const DownloadMultipleArtifactsStrategy&) = delete;
		DownloadMultipleArtifactsStrategy &operator=(const DownloadMultipleArtifactsStrategy&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_DOWNLOAD_MULTIPLE_ARTIFACTS_STRATEGY_H__
