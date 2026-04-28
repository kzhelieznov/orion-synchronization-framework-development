//------------------------------------------------------------
// Name: UploadDelegate.cpp
//
// Description: UploadDelegate class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Base/Uuid.h"
#include "Cloud/SessionManager.h"
#include "Cloud/UploadDelegate.h"
#include "Cloud/UploadProgress.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"
#include <bridgesdk/core/CloudInfo.h>
#include <bridgesdk/core/filesystem.hpp>
#include <bridgesdk/hxdr/IHxDRSession.h>
#include <atomic>

namespace Hexagon::Orion::Cloud
{
	struct UploadedFile
	{
		explicit UploadedFile(const char *fileName,
				      const std::string &assetId,
				      const std::string &groupedAssetId)
			: m_fileName(fileName)
			, m_assetId(assetId)
			, m_groupedAssetId(groupedAssetId)
		{}
		std::string m_fileName;
		Base::Uuid m_assetId;
		Base::Uuid m_groupedAssetId;
	};

	struct UploadDelegate::Impl
	{
		Impl(UploadDelegate &owner,
		     IUploadStrategy::Ptr uploadStrategy,
		     const Base::Uuid &assetFolderId,
		     const std::vector<std::filesystem::path> &files,
		     const Base::Uuid &assetId)
			: m_owner(owner)
			, m_assetFolderId(assetFolderId)
			, m_assetId(assetId)
			, m_uploadStrategy(uploadStrategy)
		{
			m_files.reserve(files.size());
			std::copy(files.begin(), files.end(), std::back_inserter(m_files));

			m_uploadProgress.RegisterUploadProcessCompleteCallback([this](CSL::FileUploadStatus status)
				{
					OnUploadProcessComplete(status);
				});
			m_uploadProgress.RegisterUploadProcessInitiatedCallback([this]()
				{
					OnInitialization();
				});
			m_uploadProgress.RegisterIndividualUploadCompleteCallback([this](const char *fileName,
											 const std::string &assetId,
											 const std::string &groupedAssetId,
											 CSL::FileUploadStatus status,
											 const std::string &message)
				{
					OnSingleUploadComplete(fileName, assetId, groupedAssetId, status, message);
				});
			m_uploadProgress.RegisterCheckToOverwriteCallback([](){return true;});
		}

		void Start()
		{
			if (m_cancelRequested.load())
			{
				Base::Logger::Log(Base::LogLevel::Info, "[UploadDelegate] Upload start skipped due to cancellation");
				return;
			}
			if (!m_uploadStrategy)
			{
				throw std::runtime_error("Upload strategy is not set");
			}
			m_uploadStrategy->Upload(m_assetFolderId, m_files, m_assetId, m_uploadProgress);
		}
		void OnInitialization()
		{
			m_uploadStarted.store(true);
			Base::Logger::Log(Base::LogLevel::Info, "[UploadDelegate] Upload started");
			m_owner.UploadStarted.NotifyHandlers();
		}

		void OnSingleUploadComplete(const char *fileName,
					    const std::string &assetId,
					    const std::string &groupedAssetId,
					    CSL::FileUploadStatus status,
					    const std::string &message)
		{
			if (m_cancelRequested.load())
			{
				Base::Logger::Log(Base::LogLevel::Info, "[UploadDelegate] Upload of file '{}' skipped due to cancellation", fileName);
				return;
			}
			if (status == CSL::FileUploadStatus::FileUploadStatus_UploadCompleted)
			{
				auto &framework = SynchronizationFramework::GetInstance();
				auto &graphQLManager = framework.GetGraphQLManager();
				Base::Logger::Log(Base::LogLevel::Info, "[UploadDelegate] File uploaded: {}, asset ID: {}, grouped asset ID: {}", fileName, assetId, groupedAssetId);
				m_uploadedFiles.emplace_back(fileName, assetId, groupedAssetId);
			}
			else
			{
				m_hasError.store(true);
				Base::Logger::Log(Base::LogLevel::Warning, "[UploadDelegate] Upload error: {:#x}", static_cast<int>(status));
				//m_owner.UploadError.NotifyHandlers("Upload error");
			}
		}

		void OnUploadProcessComplete(CSL::FileUploadStatus status)
		{
			if (m_cancelRequested.load())
			{
				Base::Logger::Log(Base::LogLevel::Info, "[UploadDelegate] Upload process completed after cancellation");
				m_owner.UploadCanceled.NotifyHandlers();
				return;
			}
			if (status != CSL::FileUploadStatus::FileUploadStatus_UploadCompleted)
			{
				m_hasError.store(true);
			}

			if (m_hasError.load())
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[UploadDelegate] Upload error: {:#x}", static_cast<int>(status));
				m_owner.UploadError.NotifyHandlers("Upload error");
			}
			else
			{
				// notify and get uploaded file artifact id
				Base::Logger::Log(Base::LogLevel::Info, "[UploadDelegate] Upload succeeded");
				std::vector<UploadedFileData> uploadedFileIds;

				uploadedFileIds.reserve(m_uploadedFiles.size());
				std::transform(m_uploadedFiles.begin(),
					       m_uploadedFiles.end(),
					       std::back_inserter(uploadedFileIds),
					       [](const UploadedFile &file) { return std::make_tuple(file.m_fileName, file.m_assetId, file.m_groupedAssetId); });
				m_owner.UploadCompleted.NotifyHandlers(std::move(uploadedFileIds));
			}
		}

		void Cancel()
		{
			m_cancelRequested.store(true);
			if (!m_uploadStarted.load())
			{
				Base::Logger::Log(Base::LogLevel::Info, "[UploadDelegate] Cancel requested before upload started");
				m_owner.UploadCanceled.NotifyHandlers();
				return;
			}
			m_uploadProgress.Cancel();
		}

		bool HasError() const
		{
			return m_hasError.load();
		}
	private:
		UploadDelegate &m_owner;
		Base::Uuid m_assetFolderId;
		Base::Uuid m_assetId;
		std::vector<std::filesystem::path> m_files;
		std::vector<UploadedFile> m_uploadedFiles;
		UploadProgress m_uploadProgress;
		HxDR::AssetParameters m_assetParameters;
		HxDR::HxDRUploadParameters m_uploadParameters;
		HxDR::HxDRCloudFile m_asset;
		IUploadStrategy::Ptr m_uploadStrategy;
		std::atomic<bool> m_hasError{false};
		std::atomic<bool> m_uploadStarted{false};
		std::atomic<bool> m_cancelRequested{false};
	};

	UploadDelegate::UploadDelegate(IUploadStrategy::Ptr uploadStrategy,
				       const Base::Uuid &assetFolderId,
				       const std::vector<std::filesystem::path> &files,
				       const Base::Uuid &assetId)
		: m_pImpl(std::make_unique<Impl>(*this, uploadStrategy, assetFolderId, files, assetId))
	{
	}

	UploadDelegate::~UploadDelegate() = default;

	UploadDelegate::Ptr UploadDelegate::Create(IUploadStrategy::Ptr uploadStrategy,
						   const Base::Uuid &assetFolderId,
						   const std::vector<std::filesystem::path> &files,
						   const Base::Uuid &assetId)
	{
		return Ptr(new UploadDelegate(uploadStrategy, assetFolderId, files, assetId));
	}

	bool UploadDelegate::HasError() const
	{
		return m_pImpl->HasError();
	}

	void UploadDelegate::Cancel()
	{
		return m_pImpl->Cancel();
	}

	void UploadDelegate::Start()
	{
		m_pImpl->Start();
	}
}

