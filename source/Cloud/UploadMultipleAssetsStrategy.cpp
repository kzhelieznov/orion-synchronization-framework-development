//------------------------------------------------------------
// Name: UploadMultipleAssetsStrategy.cpp
//
// Description: UploadMultipleAssetsStrategy class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Base/Uuid.h"
#include "Cloud/SessionManager.h"
#include "Cloud/UploadMultipleAssetsStrategy.h"
#include "Cloud/UploadProgress.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"
#include <bridgesdk/core/CloudInfo.h>
#include <bridgesdk/core/filesystem.hpp>
#include <bridgesdk/hxdr/IHxDRSession.h>

namespace Hexagon::Orion::Cloud
{
	struct UploadMultipleAssetsStrategy::Impl
	{
		Impl()
		{
		}

		void Upload(const Base::Uuid &assetFolderId,
			    const std::vector<std::filesystem::path> &files,
			    const Base::Uuid &assetId,
			    CSL::IProgress &progress)
		{
			Base::Logger::Log(Base::LogLevel::Info, "[UploadMultipleAssetsStrategy] Preparing data to upload...");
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
				/*m_assetParameters.SetAssetType(HxDR::AssetTypes::GENERIC_MULTI_FILE_UPLOAD);
				m_assetParameters.SetDescription("Point cloud data");
				m_assetParameters.AddFiles(m_files);*/

				for (const auto &file : files)
				{
					m_subFiles.emplace_back(file.string(), file.filename().string());
				}
				if (hxdrSession->AddFilesToAsset(m_asset, m_subFiles, m_message, &progress, true) != CSL::FileUploadStatus::FileUploadStatus_UploadInProgress)
				{
					Base::Logger::Log(Base::LogLevel::Error, "[UploadMultipleAssetsStrategy] Failed to add files to asset: {}", m_message);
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
		HxDR::SubFiles m_subFiles;
		std::string m_message;
	};

	UploadMultipleAssetsStrategy::UploadMultipleAssetsStrategy()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	UploadMultipleAssetsStrategy::~UploadMultipleAssetsStrategy() = default;

	UploadMultipleAssetsStrategy::Ptr UploadMultipleAssetsStrategy::Create()
	{
		return Ptr(new UploadMultipleAssetsStrategy);
	}

	void UploadMultipleAssetsStrategy::Upload(const Base::Uuid &assetFolderId,
						  const std::vector<std::filesystem::path> &files,
						  const Base::Uuid &assetId,
						  CSL::IProgress &progress)
	{
		m_pImpl->Upload(assetFolderId, files, assetId, progress);
	}
}

