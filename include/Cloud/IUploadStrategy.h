//------------------------------------------------------------
// Name: IUploadStrategy.h
//
// Description: Header for IUploadStrategy interface
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_UPLOAD_STRATEGY_INTERFACE_H__
#define __HEXAGON_ORION_CLOUD_UPLOAD_STRATEGY_INTERFACE_H__

#include "Base/Uuid.h"
#include "Event/Event.h"

#include <filesystem>
#include <memory>

namespace CSL
{
	class IProgress;
}

namespace Hexagon::Orion::Cloud
{
	class IUploadStrategy
	{
	public:
		using Ptr = std::shared_ptr<IUploadStrategy>;
		virtual ~IUploadStrategy() = default;

		virtual void Upload(const Base::Uuid &assetFolderId,
				    const std::vector<std::filesystem::path> &files,
				    const Base::Uuid &assetId,
				    CSL::IProgress &progress) = 0;
	};
}

#endif // __HEXAGON_ORION_CLOUD_UPLOAD_STRATEGY_INTERFACE_H__
