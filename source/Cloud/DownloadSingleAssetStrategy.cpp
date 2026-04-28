//------------------------------------------------------------
// Name: DownloadSingleAssetStrategy.cpp
//
// Description: Implementation for DownloadSingleAssetStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Cloud/DownloadDelegate.h"
#include "Cloud/DownloadProgress.h"
#include "Cloud/DownloadSingleAssetStrategy.h"
#include "Cloud/SessionManager.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"

#include <bridgesdk/core/CloudSessionManager.h>
#include <bridgesdk/hxdr/IHxDRSession.h>
#include <set>

namespace Hexagon::Orion::Cloud
{
	struct DownloadSingleAssetStrategy::Impl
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
				CSL::CloudFolder folder;
				folder.SetId(folderId);
				folder.SetProjectId(configurationManager.GetCurrentProjectId().ToString());
				if (session->GetData(folder, true) != CSL::RetrieveStatus::RetrieveStatus_Successful)
				{
					throw std::runtime_error("Can't get parent folder data");
				}
				for (const auto &cloudFile : folder.GetFiles())
				{
					if (Base::Uuid(cloudFile->GetId()) == groupedAssetId)
					{
						m_downloadParameters.AddFile(*cloudFile, destination.string());
						session->Download(m_downloadParameters, &progress);
						return;
					}
				}
				throw std::runtime_error("File not found");
			}
			else
			{
				throw std::runtime_error("No session");
			}
		}
	private:
		CSL::DownloadParameters m_downloadParameters;
	};

	DownloadSingleAssetStrategy::DownloadSingleAssetStrategy()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	DownloadSingleAssetStrategy::~DownloadSingleAssetStrategy() = default;

	DownloadSingleAssetStrategy::Ptr DownloadSingleAssetStrategy::Create()
	{
		return Ptr(new DownloadSingleAssetStrategy);
	}

	void DownloadSingleAssetStrategy::Download(const Base::Uuid &folderId,
						   const Base::Uuid &groupedAssetId,
						   const std::set<Base::Uuid> &subfileIds,
						   const std::filesystem::path &destination,
						   CSL::IProgress &progress)
	{
		m_pImpl->Download(folderId, groupedAssetId, subfileIds, destination, progress);
	}
}
