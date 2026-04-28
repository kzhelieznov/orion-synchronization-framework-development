//------------------------------------------------------------
// Name: DownloadMultipleAssetsStrategy.cpp
//
// Description: Implementation for DownloadMultipleAssetsStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Cloud/DownloadDelegate.h"
#include "Cloud/DownloadMultipleAssetsStrategy.h"
#include "Cloud/DownloadProgress.h"
#include "Cloud/SessionManager.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"

#include <bridgesdk/core/CloudSessionManager.h>
#include <bridgesdk/hxdr/IHxDRSession.h>
#include <set>


namespace Hexagon::Orion::Cloud
{
	struct DownloadMultipleAssetsStrategy::Impl
	{
		Impl() = default;

		void Download(const Base::Uuid &folderId,
			      const Base::Uuid &groupedAssetId,
			      const std::set<Base::Uuid> &subfileIds,
			      const std::filesystem::path &destination,
			      CSL::IProgress &progress)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sessionManager = framework.GetSessionManager();
			auto &configurationManager = framework.GetConfigurationManager();
			if (auto session = sessionManager.GetSession())
			{
				if (!session->IsLoggedIn())
				{
					throw std::runtime_error("Session lost");
				}
				HxDR::HxDRCloudFolder folder;
				folder.SetId(folderId);
				folder.SetProjectId(configurationManager.GetCurrentProjectId().ToString());
				if (session->GetData(folder, true) != CSL::RetrieveStatus::RetrieveStatus_Successful)
				{
					throw std::runtime_error("Can't get parent folder data");
				}

				m_filesToDownload.clear();
				const auto &cloudFiles = folder.GetHxDRFiles();
				for (const auto &cloudFile : cloudFiles)
				{
					const auto &hxdrFiles = cloudFile->GetFiles();
					if (hxdrFiles.has_value())
					{
						for (const auto &hxdrFile : hxdrFiles.value())
						{
							if (subfileIds.count(Base::Uuid(hxdrFile.GetFileId())))
							{
								m_filesToDownload.push_back(hxdrFile);
							}
						}
					}
				}
				if (m_filesToDownload.size() != subfileIds.size())
				{
					throw std::runtime_error("Some files not found");
				}
				if (auto hxdrSession = std::dynamic_pointer_cast<CSL::IHxDRSession>(session))
				{
					m_message.clear();
					CSL::FileDownloadStatus status = hxdrSession->DownloadSubFiles(m_filesToDownload,
												       destination,
												       m_message,
												       &progress,
												       true);
					if (status != CSL::FileDownloadStatus::FileDownloadStatus_DownloadInProgress)
					{
						throw std::runtime_error("Download failed: " + m_message);
					}
				}
				else
				{
					throw std::runtime_error("No HxDR session");
				}
			}
			else
			{
				throw std::runtime_error("No session");
			}
		}
	private:
		HxDR::Files m_filesToDownload;
		std::set<Base::Uuid> m_subfileIds;
		std::string m_message;
	};

	DownloadMultipleAssetsStrategy::DownloadMultipleAssetsStrategy()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	DownloadMultipleAssetsStrategy::~DownloadMultipleAssetsStrategy() = default;

	DownloadMultipleAssetsStrategy::Ptr DownloadMultipleAssetsStrategy::Create()
	{
		return Ptr(new DownloadMultipleAssetsStrategy);
	}

	void DownloadMultipleAssetsStrategy::Download(const Base::Uuid &folderId,
						      const Base::Uuid &groupedAssetId,
						      const std::set<Base::Uuid> &subfileIds,
						      const std::filesystem::path &destination,
						      CSL::IProgress &progress)
	{
		return m_pImpl->Download(folderId, groupedAssetId, subfileIds, destination, progress);
	}
}
