//------------------------------------------------------------
// Name: UploadMultipleAssetsStrategy.h
//
// Description: Header for UploadMultipleAssetsStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_UPLOAD_MULTIPLE_ASSETS_STRATEGY_H__
#define __HEXAGON_ORION_CLOUD_UPLOAD_MULTIPLE_ASSETS_STRATEGY_H__

#include "Base/Uuid.h"
#include "Event/Event.h"
#include "IUploadStrategy.h"

#include <filesystem>
#include <memory>

namespace Hexagon::Orion::Cloud
{
	class UploadMultipleAssetsStrategy : public IUploadStrategy
	{
	public:
		using Ptr = std::shared_ptr<UploadMultipleAssetsStrategy>;
		~UploadMultipleAssetsStrategy();

		static Ptr Create();

		void Upload(const Base::Uuid &assetFolderId,
			    const std::vector<std::filesystem::path> &files,
			    const Base::Uuid &assetId,
			    CSL::IProgress &progress) override;

	private:
		UploadMultipleAssetsStrategy();
		UploadMultipleAssetsStrategy(const UploadMultipleAssetsStrategy&) = delete;
		UploadMultipleAssetsStrategy &operator=(const UploadMultipleAssetsStrategy&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_UPLOAD_MULTIPLE_ASSETS_STRATEGY_H__
