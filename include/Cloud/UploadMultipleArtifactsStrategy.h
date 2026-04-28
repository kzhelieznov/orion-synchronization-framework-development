//------------------------------------------------------------
// Name: UploadMultipleArtifactsStrategy.h
//
// Description: Header for UploadMultipleArtifactsStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_UPLOAD_MULTIPLE_ARTIFACTS_STRATEGY_H__
#define __HEXAGON_ORION_CLOUD_UPLOAD_MULTIPLE_ARTIFACTS_STRATEGY_H__

#include "Base/Uuid.h"
#include "Event/Event.h"
#include "IUploadStrategy.h"

#include <filesystem>
#include <memory>

namespace Hexagon::Orion::Cloud
{
	class UploadMultipleArtifactsStrategy : public IUploadStrategy
	{
	public:
		enum class ArtifactType
		{
			LWPO,
			HSPC,
			E57,
			Raw
		};

		enum class DataType
		{
			PointCloud,
			SubSampledPointCloud,
			DirectionalPointCloud
		};

		using Ptr = std::shared_ptr<UploadMultipleArtifactsStrategy>;
		~UploadMultipleArtifactsStrategy();

		static Ptr Create(DataType dataType, ArtifactType artifactType);

		void Upload(const Base::Uuid &assetFolderId,
			    const std::vector<std::filesystem::path> &files,
			    const Base::Uuid &assetId,
			    CSL::IProgress &progress) override;

	private:
		UploadMultipleArtifactsStrategy(DataType dataType, ArtifactType artifactType);
		UploadMultipleArtifactsStrategy(const UploadMultipleArtifactsStrategy&) = delete;
		UploadMultipleArtifactsStrategy &operator=(const UploadMultipleArtifactsStrategy&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_UPLOAD_MULTIPLE_ARTIFACTS_STRATEGY_H__
