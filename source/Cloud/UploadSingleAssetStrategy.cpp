//------------------------------------------------------------
// Name: UploadSingleAssetStrategy.cpp
//
// Description: UploadSingleAssetStrategy class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Base/Uuid.h"
#include "Cloud/SessionManager.h"
#include "Cloud/UploadSingleAssetStrategy.h"
#include "Cloud/UploadProgress.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"
#include <bridgesdk/core/CloudInfo.h>
#include <bridgesdk/core/filesystem.hpp>
#include <bridgesdk/hxdr/IHxDRSession.h>

namespace Hexagon::Orion::Cloud
{
	struct UploadSingleAssetStrategy::Impl
	{
		Impl()
		{
		}

		void Upload(const Base::Uuid &assetFolderId,
			    const std::vector<std::filesystem::path> &files,
			    const Base::Uuid &assetId,
			    CSL::IProgress &progress)
		{
			Base::Logger::Log(Base::LogLevel::Info, "[UploadSingleAssetStrategy] Preparing data to upload...");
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

				if (!assetId.IsNull())
				{
					throw std::runtime_error("Asset already exists");
				}

				if (files.empty())
				{
					throw std::runtime_error("No files to upload");
				}

				if (files.size() > 1)
				{
					Base::Logger::Log(Base::LogLevel::Warning,
								 "[UploadSingleAssetStrategy] More than one file provided, only the first will be uploaded");
				}

				CSL::CloudFolder folder;
				folder.SetId(assetFolderId.ToString());
				folder.SetProjectId(configurationManager.GetCurrentProjectId().ToString());

				if (session->GetData(folder) == CSL::RetrieveStatus::RetrieveStatus_Successful)
				{
					m_assetParameters.SetAssetType(HxDR::AssetTypes::GENERIC_SINGLE_FILE_UPLOAD);
					m_assetParameters.SetAssetPath(files.front());
					m_uploadParameters.SetPathFolder(folder);
					m_uploadParameters.AddFile(m_assetParameters);
					m_uploadParameters.SetFlagToAbortIfDuplicateExists(false);
					session->Upload(m_uploadParameters, &progress);
				}
				else
				{
					throw std::runtime_error("Can't get parent folder data");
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
	};

	UploadSingleAssetStrategy::UploadSingleAssetStrategy()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	UploadSingleAssetStrategy::~UploadSingleAssetStrategy() = default;

	UploadSingleAssetStrategy::Ptr UploadSingleAssetStrategy::Create()
	{
		return Ptr(new UploadSingleAssetStrategy);
	}

	void UploadSingleAssetStrategy::Upload(const Base::Uuid &assetFolderId,
					       const std::vector<std::filesystem::path> &files,
					       const Base::Uuid &assetId,
					       CSL::IProgress &progress)
	{
		m_pImpl->Upload(assetFolderId, files, assetId, progress);
	}
}

