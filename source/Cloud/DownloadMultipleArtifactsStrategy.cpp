//------------------------------------------------------------
// Name: DownloadMultipleArtifactsStrategy.cpp
//
// Description: Implementation for DownloadMultipleArtifactsStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Cloud/DownloadDelegate.h"
#include "Cloud/DownloadMultipleArtifactsStrategy.h"
#include "Cloud/DownloadProgress.h"
#include "Cloud/SessionManager.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"

#include <bridgesdk/core/CloudSessionManager.h>
#include <bridgesdk/hxdr/IHxDRSession.h>
#include <set>

namespace Hexagon::Orion::Cloud
{
	struct DownloadMultipleArtifactsStrategy::Impl
	{
		Impl(bool autoextract) : m_autoextract(autoextract)
		{
		}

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

				m_filesToDownload.Clear();
				// TODO: Wait for the autoextract option for the artifacts
				unsigned artifactsCount = 0;
				const auto &cloudFiles = folder.GetHxDRFiles();
				m_filesToDownload.SetDownloadPath(destination);
				for (const auto &cloudFile : cloudFiles)
				{
					const auto &artifacts = cloudFile->GetArtifacts();
					if (artifacts.has_value())
					{
						for (const auto &artifact : artifacts.value())
						{
							if (subfileIds.count(Base::Uuid(artifact.GetArtifactUuid())))
							{
								m_filesToDownload.AddArtifact(artifact);
								++artifactsCount;
							}
						}
					}
				}
				if (artifactsCount != subfileIds.size())
				{
					throw std::runtime_error("Some files not found");
				}
				if (auto hxdrSession = std::dynamic_pointer_cast<CSL::IHxDRSession>(session))
				{
					m_message.clear();
					CSL::FileDownloadStatus status = hxdrSession->DownloadArtifacts(m_filesToDownload,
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
		HxDR::DownloadArtifactParameters m_filesToDownload;
		bool m_autoextract;
		std::string m_message;
	};

	DownloadMultipleArtifactsStrategy::DownloadMultipleArtifactsStrategy(bool autoextract)
		: m_pImpl(std::make_unique<Impl>(autoextract))
	{
	}

	DownloadMultipleArtifactsStrategy::~DownloadMultipleArtifactsStrategy() = default;

	DownloadMultipleArtifactsStrategy::Ptr DownloadMultipleArtifactsStrategy::Create(bool autoextract)
	{
		return Ptr(new DownloadMultipleArtifactsStrategy(autoextract));
	}

	void DownloadMultipleArtifactsStrategy::Download(const Base::Uuid &folderId,
							 const Base::Uuid &groupedAssetId,
							 const std::set<Base::Uuid> &subfileIds,
							 const std::filesystem::path &destination,
							 CSL::IProgress &progress)
	{
		return m_pImpl->Download(folderId, groupedAssetId, subfileIds, destination, progress);
	}
}
