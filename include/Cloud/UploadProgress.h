//------------------------------------------------------------
// Name: UploadProgress.h
//
// Description: Header for UploadProgress class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_UPLOAD_PROGRESS_H__
#define __HEXAGON_ORION_CLOUD_UPLOAD_PROGRESS_H__

#include "AbstractProgress.h"

namespace Hexagon::Orion::Cloud
{
	class UploadProgress : public AbstractProgress
	{
	public:
		using CheckToOverwriteCallback = std::function<bool(void)>;
		using IndividualUploadCompleteCallback =
			std::function<void(const char *,
					   const std::string &,
					   const std::string &,
					   CSL::FileUploadStatus,
					   const std::string &)>;
		using UploadProcessInitiatedCallback = std::function<void()>;
		using UploadProcessCompleteCallback = std::function<void(CSL::FileUploadStatus)>;

		// -----------------------------------------------------------------------------
		//                          UPLOAD EVENTS
		// -----------------------------------------------------------------------------

		void OnUploadProcessInitiated() override;
		void OnIndividualUploadComplete(const char *fileName,
						const std::string &assetId,
						const std::string &groupedAssetId,
						CSL::FileUploadStatus status,
						const std::string &message) override;
		void OnUploadProcessComplete(CSL::FileUploadStatus status) override;
		bool CheckToOverwriteExistingFile() override;
		bool Progress(std::streamsize length, std::streamsize size) override;
		void Cancel();

		void RegisterUploadProcessInitiatedCallback(UploadProcessInitiatedCallback callback);
		void RegisterIndividualUploadCompleteCallback(IndividualUploadCompleteCallback callback);
		void RegisterUploadProcessCompleteCallback(UploadProcessCompleteCallback callback);
		void RegisterCheckToOverwriteCallback(CheckToOverwriteCallback callback);
	private:
		CheckToOverwriteCallback m_checkToOverwriteCallback;
		IndividualUploadCompleteCallback m_individualUploadCompleteCallback;
		UploadProcessCompleteCallback m_uploadProcessCompleteCallback;
		UploadProcessInitiatedCallback m_uploadProcessInitiatedCallback;

		bool m_isCanceled = false;
	};
}
#endif // __HEXAGON_ORION_CLOUD_UPLOAD_PROGRESS_H__
