//------------------------------------------------------------
// Name: DownloadDelegate.cpp
//
// Description: DownloadDelegate class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Cloud/DownloadDelegate.h"
#include "Cloud/DownloadProgress.h"
#include "Cloud/SessionManager.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"

#include <bridgesdk/core/CloudSessionManager.h>
#include <bridgesdk/hxdr/IHxDRSession.h>
#include <atomic>
#include <set>
namespace Hexagon::Orion::Cloud
{
	struct DownloadedFile
	{
		explicit DownloadedFile(const char *fileName,
					const std::string &assetId,
					const std::string &groupedAssetId)
			: m_fileName(fileName)
			, m_assetId(assetId)
			, m_groupedAssetId(groupedAssetId) {}
		std::string m_fileName;
		Base::Uuid m_assetId;
		Base::Uuid m_groupedAssetId;
	};

	struct DownloadDelegate::Impl
	{
		Impl(DownloadDelegate &owner,
		     IDownloadStrategy::Ptr downloadStrategy,
		     const Base::Uuid &folderId,
		     const Base::Uuid &groupedAssetId,
		     std::span<const Base::Uuid> subfileIds,
		     const std::filesystem::path &destination)
		: m_owner(owner)
		, m_downloadStrategy(downloadStrategy)
		, m_folderId(folderId)
		, m_groupedAssetId(groupedAssetId)
		, m_subfileIds(subfileIds.begin(), subfileIds.end())
		, m_destination(destination)
		{
			m_downloadProgress.RegisterDownloadProcessCompleteCallback([this](CSL::FileDownloadStatus status)
										   {
				OnDownloadProcessComplete(status);
			});
			m_downloadProgress.RegisterDownloadProcessInitiatedCallback([this]()
										    {
				OnInitialization();
			});
			m_downloadProgress.RegisterIndividualDownloadCompleteCallback([this](const char *fileName,
											     const std::string &assetId,
											     const std::string &groupedAssetId,
											     CSL::FileDownloadStatus status,
											     const std::string &message)
										      {
				OnSingleDownloadComplete(fileName, assetId, groupedAssetId, status, message);
			});
		}

		void Start()
		{
			if (m_cancelRequested.load())
			{
				Base::Logger::Log(Base::LogLevel::Info, "[DownloadDelegate] Download start skipped due to cancellation");
				return;
			}
			if (!m_downloadStrategy)
			{
				throw std::runtime_error("Upload strategy is not set");
			}
			m_downloadStrategy->Download(m_folderId, m_groupedAssetId, m_subfileIds, m_destination, m_downloadProgress);
		}

		void OnInitialization()
		{
			m_downloadStarted.store(true);
			Base::Logger::Log(Base::LogLevel::Info, "[DownloadDelegate] Download started");
			m_owner.DownloadStarted.NotifyHandlers();
		}

		void OnSingleDownloadComplete(const char *fileName,
					      const std::string &assetId,
					      const std::string &groupedAssetId,
					      CSL::FileDownloadStatus status,
					      const std::string &message)
		{
			if (m_cancelRequested.load())
			{
				Base::Logger::Log(Base::LogLevel::Info, "[DownloadDelegate] Download of file '{}' skipped due to cancellation", fileName);
				return;
			}
			if (status == CSL::FileDownloadStatus::FileDownloadStatus_DownloadCompleted)
			{
				auto &framework = SynchronizationFramework::GetInstance();
				auto &graphQLManager = framework.GetGraphQLManager();

				Base::Logger::Log(Base::LogLevel::Info, "[DownloadDelegate] File downloaded: {}", fileName);
				m_downloadedFiles.emplace_back(fileName, assetId, groupedAssetId);
			}
			else
			{
				m_hasError = true;
				Base::Logger::Log(Base::LogLevel::Warning,
					"[DownloadDelegate] Download error: {:#x}", static_cast<int>(status));
				// Do not notify here, because
				//m_owner.DownloadError.NotifyHandlers("Download error");
			}
		}

		void OnDownloadProcessComplete(CSL::FileDownloadStatus status)
		{
			if (m_cancelRequested.load())
			{
				Base::Logger::Log(Base::LogLevel::Info, "[DownloadDelegate] Download process completed after cancellation");
				m_owner.DownloadCanceled.NotifyHandlers();
				return;
			}
			// TODO: Improve verification: verify file size, checksum, id.
			if (status != CSL::FileDownloadStatus::FileDownloadStatus_DownloadCompleted)
			{
				m_hasError.store(true);
			}
			if (m_hasError.load())
			{
				Base::Logger::Log(Base::LogLevel::Warning,
					"[DownloadDelegate] Download error: {:#x}", static_cast<int>(status));
			}
			else if (!m_subfileIds.empty() && (m_downloadedFiles.size() != m_subfileIds.size()))
			{
				m_hasError.store(true);
				Base::Logger::Log(Base::LogLevel::Warning,
					"[DownloadDelegate] Download error: not all files downloaded");

			}

			if (m_hasError.load())
			{
				for (const auto &file : m_downloadedFiles)
				{
					std::filesystem::remove(file.m_fileName);
				}
				m_owner.DownloadError.NotifyHandlers("Download error");
			}
			else
			{
				Base::Logger::Log(Base::LogLevel::Info, "[DownloadDelegate] Download succeeded");
				std::vector<DownloadedFileData> downloadedFileData;
				downloadedFileData.reserve(m_downloadedFiles.size());
				std::transform(m_downloadedFiles.begin(),
					       m_downloadedFiles.end(),
					       std::back_inserter(downloadedFileData),
					       [](const DownloadedFile &file) {
						       return std::make_tuple(file.m_fileName, file.m_assetId, file.m_groupedAssetId);
					       });
				m_owner.DownloadCompleted.NotifyHandlers(std::move(downloadedFileData));
			}
		}

		void Cancel()
		{
			m_cancelRequested.store(true);
			if (!m_downloadStarted.load())
			{
				Base::Logger::Log(Base::LogLevel::Info, "[DownloadDelegate] Cancel requested before download started");
				m_owner.DownloadCanceled.NotifyHandlers();
				return;
			}
			m_downloadProgress.Cancel();
		}

		bool HasError() const
		{
			return m_hasError.load();
		}
	private:
		DownloadDelegate &m_owner;
		IDownloadStrategy::Ptr m_downloadStrategy;
		Base::Uuid m_groupedAssetId;
		Base::Uuid m_folderId;
		std::set<Base::Uuid> m_subfileIds;
		std::vector<DownloadedFile> m_downloadedFiles;
		std::filesystem::path m_destination;
		DownloadProgress m_downloadProgress;
		HxDR::Files m_filesToDownload;
		CSL::DownloadParameters m_downloadParameters;
		std::atomic<bool> m_hasError{false};
		std::atomic<bool> m_downloadStarted{false};
		std::atomic<bool> m_cancelRequested{false};
	};

	DownloadDelegate::DownloadDelegate(IDownloadStrategy::Ptr downloadStrategy,
					   const Base::Uuid &folderId,
					   const Base::Uuid &groupedAssetId,
					   std::span<const Base::Uuid> subfileIds,
					   const std::filesystem::path &destination)
		: m_pImpl(std::make_unique<Impl>(*this, downloadStrategy, folderId, groupedAssetId, subfileIds, destination))
	{
	}

	DownloadDelegate::~DownloadDelegate() = default;

	DownloadDelegate::Ptr DownloadDelegate::Create(IDownloadStrategy::Ptr downloadStrategy,
						       const Base::Uuid &folderId,
						       const Base::Uuid &groupedAssetId,
						       std::span<const Base::Uuid> subfileIds,
						       const std::filesystem::path &destination)
	{
		return Ptr(new DownloadDelegate(downloadStrategy, folderId, groupedAssetId, subfileIds, destination));
	}

	void DownloadDelegate::Start()
	{
		m_pImpl->Start();
	}

	void DownloadDelegate::Cancel()
	{
		m_pImpl->Cancel();
	}

	bool DownloadDelegate::HasError() const
	{
		return m_pImpl->HasError();
	}
}
