//------------------------------------------------------------
// Name: UploadProgress.cpp
//
// Description: UploadProgress class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#include "Cloud/UploadProgress.h"

namespace Hexagon::Orion::Cloud
{
	// -----------------------------------------------------------------------------
	//                          UPLOAD EVENTS
	// -----------------------------------------------------------------------------
	void UploadProgress::OnUploadProcessInitiated()
	{
		if (m_uploadProcessInitiatedCallback)
		{
			m_uploadProcessInitiatedCallback();
		}
	}

	void UploadProgress::OnIndividualUploadComplete(const char *fileName,
							const std::string &assetId,
							const std::string &groupedAssetId,
							CSL::FileUploadStatus status,
							const std::string &message)
	{
		if (m_individualUploadCompleteCallback)
		{
			m_individualUploadCompleteCallback(fileName, assetId, groupedAssetId, status, message);
		}
	}

	void UploadProgress::OnUploadProcessComplete(CSL::FileUploadStatus status)
	{
		if (m_uploadProcessCompleteCallback)
		{
			m_uploadProcessCompleteCallback(status);
		}
	}

	bool UploadProgress::CheckToOverwriteExistingFile()
	{
		if (m_checkToOverwriteCallback)
		{
			return m_checkToOverwriteCallback();
		}
		return false;
	}

	bool UploadProgress::Progress(std::streamsize length, std::streamsize size)
	{
//		std::cout << "Upload progress: " << length << " of total: " << size << std::endl;
		return !m_isCanceled;
	}

	void UploadProgress::RegisterUploadProcessInitiatedCallback(UploadProcessInitiatedCallback callback)
	{
		m_uploadProcessInitiatedCallback = callback;
	}

	void UploadProgress::RegisterIndividualUploadCompleteCallback(IndividualUploadCompleteCallback callback)
	{
		m_individualUploadCompleteCallback = callback;
	}

	void UploadProgress::RegisterUploadProcessCompleteCallback(UploadProcessCompleteCallback callback)
	{
		m_uploadProcessCompleteCallback = callback;
	}

	void UploadProgress::RegisterCheckToOverwriteCallback(CheckToOverwriteCallback callback)
	{
		m_checkToOverwriteCallback = callback;
	}

	void UploadProgress::Cancel()
	{
		m_isCanceled = true;
	}
}

