//------------------------------------------------------------
// Name: UploadSingleAssetStrategy.h
//
// Description: Header for UploadSingleAssetStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_UPLOAD_SINGLE_ASSET_STRATEGY_H__
#define __HEXAGON_ORION_CLOUD_UPLOAD_SINGLE_ASSET_STRATEGY_H__

#include "Base/Uuid.h"
#include "Event/Event.h"
#include "IUploadStrategy.h"

#include <filesystem>
#include <memory>

namespace Hexagon::Orion::Cloud
{
	class UploadSingleAssetStrategy : public IUploadStrategy
	{
	public:
		using Ptr = std::shared_ptr<UploadSingleAssetStrategy>;
		~UploadSingleAssetStrategy();

		static Ptr Create();

		void Upload(const Base::Uuid &assetFolderId,
			    const std::vector<std::filesystem::path> &files,
			    const Base::Uuid &assetId,
			    CSL::IProgress &progress) override;

	private:
		UploadSingleAssetStrategy();
		UploadSingleAssetStrategy(const UploadSingleAssetStrategy&) = delete;
		UploadSingleAssetStrategy &operator=(const UploadSingleAssetStrategy&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_UPLOAD_SINGLE_ASSET_STRATEGY_H__
