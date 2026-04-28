//------------------------------------------------------------
// Name: IDownloadStrategy.h
//
// Description: Header for IDownloadStrategy interface
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_DOWNLOAD_STRATEGY_INTERFACE_H__
#define __HEXAGON_ORION_CLOUD_DOWNLOAD_STRATEGY_INTERFACE_H__

#include "Base/Uuid.h"

#include <filesystem>
#include <set>
#include <vector>

namespace CSL
{
	class IProgress;
}

namespace Hexagon::Orion::Cloud
{
	class IDownloadStrategy
	{
	public:
		using Ptr = std::shared_ptr<IDownloadStrategy>;
		virtual ~IDownloadStrategy() = default;

		virtual void Download(const Base::Uuid &folderId,
				      const Base::Uuid &groupedAssetId,
				      const std::set<Base::Uuid> &subfileIds,
				      const std::filesystem::path &destination,
				      CSL::IProgress &progress) = 0;
	};
}

#endif // __HEXAGON_ORION_CLOUD_DOWNLOAD_STRATEGY_INTERFACE_H__
