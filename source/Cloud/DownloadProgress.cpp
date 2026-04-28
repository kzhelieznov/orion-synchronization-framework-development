//------------------------------------------------------------
// Name: DownloadProgress.cpp
//
// Description: DownloadProgress class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#include "Cloud/DownloadProgress.h"

namespace Hexagon::Orion::Cloud
{
	// -----------------------------------------------------------------------------
	//                          DOWNLOAD EVENTS
	// -----------------------------------------------------------------------------
	void DownloadProgress::OnDownLoadProcessInitiated()
	{
		if (m_downloadProcessInitiatedCallback)
		{
			m_downloadProcessInitiatedCallback();
		}
	}

	void DownloadProgress::OnIndividualDownLoadComplete(const char *fileName,
							    const std::string &assetId,
							    const std::string &groupedAssetId,
							    CSL::FileDownloadStatus status,
							    const std::string &message)
	{
		if (m_individualDownloadCompleteCallback)
		{
			m_individualDownloadCompleteCallback(fileName, assetId, groupedAssetId, status, message);
		}
	}

	void DownloadProgress::OnDownLoadProcessComplete(CSL::FileDownloadStatus status)
	{
		if (m_downloadProcessCompleteCallback)
		{
			m_downloadProcessCompleteCallback(status);
		}
	}

	bool DownloadProgress::Progress(std::streamsize length, std::streamsize size)
	{
		//std::cout << "Download progress: " << length << " of total: " << size << std::endl;
		return !m_isCanceled;
	}

	void DownloadProgress::RegisterDownloadProcessInitiatedCallback(DownloadProcessInitiatedCallback callback)
	{
		m_downloadProcessInitiatedCallback = callback;
	}

	void DownloadProgress::RegisterIndividualDownloadCompleteCallback(IndividualDownloadCompleteCallback callback)
	{
		m_individualDownloadCompleteCallback = callback;
	}

	void DownloadProgress::RegisterDownloadProcessCompleteCallback(DownloadProcessCompleteCallback callback)
	{
		m_downloadProcessCompleteCallback = callback;
	}

	void DownloadProgress::Cancel()
	{
		m_isCanceled = true;
	}
}

