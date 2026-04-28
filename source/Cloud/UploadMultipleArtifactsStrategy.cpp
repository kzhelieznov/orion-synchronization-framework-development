//------------------------------------------------------------
// Name: UploadMultipleArtifactsStrategy.cpp
//
// Description: UploadMultipleArtifactsStrategy class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Base/Uuid.h"
#include "Cloud/SessionManager.h"
#include "Cloud/UploadMultipleArtifactsStrategy.h"
#include "Cloud/UploadProgress.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"
#include <bridgesdk/core/CloudInfo.h>
#include <bridgesdk/core/filesystem.hpp>
#include <bridgesdk/hxdr/IHxDRSession.h>

namespace Hexagon::Orion::Cloud
{

	struct UploadMultipleArtifactsStrategy::Impl
	{
		Impl(DataType dataType, ArtifactType artifactType)
		: m_artifactType(artifactType)
		, m_dataType(dataType)
		{
		}

		inline HxDR::HxDR_SavedFormat FromArtifactType(UploadMultipleArtifactsStrategy::ArtifactType type)
		{
			const static std::unordered_map<UploadMultipleArtifactsStrategy::ArtifactType, HxDR::HxDR_SavedFormat> typeMap = {
				{ UploadMultipleArtifactsStrategy::ArtifactType::LWPO, HxDR::HxDR_SavedFormat::LWPO },
				{ UploadMultipleArtifactsStrategy::ArtifactType::HSPC, HxDR::HxDR_SavedFormat::HSPC_PACK },
				{ UploadMultipleArtifactsStrategy::ArtifactType::E57, HxDR::HxDR_SavedFormat::E57_POINT_CLOUD },
				{ UploadMultipleArtifactsStrategy::ArtifactType::Raw, HxDR::HxDR_SavedFormat::NOT_SET }
			};

			const auto it = typeMap.find(type);
			if (it != typeMap.cend())
			{
				return it->second;
			}

			return HxDR::HxDR_SavedFormat::NOT_SET;
		}

		inline HxDR::HxDR_DataCategory FromDataType(UploadMultipleArtifactsStrategy::DataType type)
		{
			const static std::unordered_map<UploadMultipleArtifactsStrategy::DataType, HxDR::HxDR_DataCategory> typeMap = {
				{ UploadMultipleArtifactsStrategy::DataType::PointCloud, HxDR::HxDR_DataCategory::POINT_CLOUD },
				{ UploadMultipleArtifactsStrategy::DataType::SubSampledPointCloud, HxDR::HxDR_DataCategory::SUB_SAMPLED_POINT_CLOUD },
			};
			const auto it = typeMap.find(type);
			if (it != typeMap.cend())
			{
				return it->second;
			}

			return HxDR::HxDR_DataCategory::NOT_SET;
		}

		void Upload(const Base::Uuid &assetFolderId,
			    const std::vector<std::filesystem::path> &files,
			    const Base::Uuid &assetId,
			    CSL::IProgress &progress)
		{
			Base::Logger::Log(Base::LogLevel::Info, "[UploadMultipleArtifactsStrategy] Preparing data to upload...");
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sessionManager = framework.GetSessionManager();
			auto &configurationManager = framework.GetConfigurationManager();
			if (auto session = sessionManager.GetSession())
			{
				if (!session->IsLoggedIn())
				{
					throw std::runtime_error("Session lost");
				}
				auto hxdrSession = std::dynamic_pointer_cast<CSL::IHxDRSession>(session);
				if (!hxdrSession)
				{
					throw std::runtime_error("No HxDR session");
				}

				if (assetId.IsNull())
				{
					throw std::runtime_error("Asset doesn't exist");
				}

				if (files.empty())
				{
					throw std::runtime_error("No files to upload");
				}

				m_message.clear();
				m_asset.SetId(assetId.ToString());
				m_asset.SetProjectId(configurationManager.GetCurrentProjectId().ToString());

				HxDR::UploadArtifactParameters artifactParams;
				auto fileIterator = files.cbegin();
				artifactParams.SetArtifactPath(*fileIterator);
				artifactParams.SetArtifactDataCategory(FromDataType(m_dataType));
				artifactParams.SetArtifactSavedFormat(FromArtifactType(m_artifactType));

				while (++fileIterator != files.cend())
				{
					HxDR::ArtifactFileParameters artifactFile;
					artifactFile.SetArtifactFilePath(*fileIterator);
					artifactParams.AddArtifactFile(artifactFile);
				}
				m_artifacts.emplace_back(artifactParams);

				if (hxdrSession->AddArtifactToAsset(m_asset, m_artifacts, m_message, &progress, true) != CSL::FileUploadStatus::FileUploadStatus_UploadInProgress)
				{
					Base::Logger::Log(Base::LogLevel::Error, "[UploadMultipleArtifactsStrategy] Failed to add files to asset: {}", m_message);
					throw std::runtime_error("Failed to add files to asset");
				}
			}
			else
			{
				throw std::runtime_error("No session");
			}
		}
	private:
		HxDR::AssetParameters m_assetParameters;
		HxDR::HxDRUploadParameters m_uploadParameters;
		HxDR::HxDRCloudFile m_asset;
		std::string m_message;
		std::vector<HxDR::UploadArtifactParameters> m_artifacts;
		ArtifactType m_artifactType;
		DataType m_dataType;
	};

	UploadMultipleArtifactsStrategy::UploadMultipleArtifactsStrategy(DataType dataType, ArtifactType artifactType)
		: m_pImpl(std::make_unique<Impl>(dataType, artifactType))
	{
	}

	UploadMultipleArtifactsStrategy::~UploadMultipleArtifactsStrategy() = default;

	UploadMultipleArtifactsStrategy::Ptr UploadMultipleArtifactsStrategy::Create(DataType dataType,
										     ArtifactType artifactType)
	{
		return Ptr(new UploadMultipleArtifactsStrategy(dataType, artifactType));
	}

	void UploadMultipleArtifactsStrategy::Upload(const Base::Uuid &assetFolderId,
						  const std::vector<std::filesystem::path> &files,
						  const Base::Uuid &assetId,
						     CSL::IProgress &progress)
	{
		m_pImpl->Upload(assetFolderId, files, assetId, progress);
	}
}

