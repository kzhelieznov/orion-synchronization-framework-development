//------------------------------------------------------------
// Name: DownloadProgress.h
//
// Description: Header for DownloadProgress class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_DOWNLOAD_PROGRESS_H__
#define __HEXAGON_ORION_CLOUD_DOWNLOAD_PROGRESS_H__

#include "AbstractProgress.h"

namespace Hexagon::Orion::Cloud
{
	class DownloadProgress : public AbstractProgress
	{
	public:
		using DownloadProcessInitiatedCallback = std::function<void()>;
		using IndividualDownloadCompleteCallback =
			std::function<void(const char *,
					   const std::string &,
					   const std::string &,
					   CSL::FileDownloadStatus,
					   const std::string &)>;
		using DownloadProcessCompleteCallback = std::function<void(CSL::FileDownloadStatus)>;

		// -----------------------------------------------------------------------------
		//                          DOWNLOAD EVENTS
		// -----------------------------------------------------------------------------
		
		void OnDownLoadProcessInitiated() override;
		void OnIndividualDownLoadComplete(const char *fileName,
						  const std::string &assetId,
						  const std::string &groupedAssetId,
						  CSL::FileDownloadStatus status,
						  const std::string &message) override;
		void OnDownLoadProcessComplete(CSL::FileDownloadStatus status) override;
		bool Progress(std::streamsize length, std::streamsize size) override;

		void RegisterDownloadProcessInitiatedCallback(DownloadProcessInitiatedCallback callback);
		void RegisterIndividualDownloadCompleteCallback(IndividualDownloadCompleteCallback callback);
		void RegisterDownloadProcessCompleteCallback(DownloadProcessCompleteCallback callback);
		void Cancel();
	private:
		DownloadProcessInitiatedCallback m_downloadProcessInitiatedCallback;
		IndividualDownloadCompleteCallback m_individualDownloadCompleteCallback;
		DownloadProcessCompleteCallback m_downloadProcessCompleteCallback;
		bool m_isCanceled = false;
	};
}
#endif // __HEXAGON_ORION_CLOUD_DOWNLOAD_PROGRESS_H__
