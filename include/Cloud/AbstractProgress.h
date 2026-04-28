//------------------------------------------------------------
// Name: AbstractProgress.h
//
// Description: Header for AbstractProgress class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_ABSTRACT_PROGRESS_H__
#define __HEXAGON_ORION_CLOUD_ABSTRACT_PROGRESS_H__

#include <bridgesdk/core/CloudInfo.h>
#include <bridgesdk/core/IProgress.h>

namespace Hexagon::Orion::Cloud
{
	class AbstractProgress : public CSL::IProgress
	{
	public:
		// -----------------------------------------------------------------------------
		//                          AUTHENTICATION EVENTS
		// -----------------------------------------------------------------------------
		void OnAuthenticationProcessInitiated() override {}
		void OnAuthenticationProcessComplete(CSL::AuthenticationStatus, const std::string &) override {}
		void OnSessionTokensRefreshed(const std::string &, const std::string &) override {}
		void StatusInfo(CSL::AuthenticationStatus) override {}
		void OnDeviceAuthorizationRequired(const std::string &) override {}


		// -----------------------------------------------------------------------------
		//                          DOWNLOAD EVENTS
		// -----------------------------------------------------------------------------
		
		void OnDownLoadProcessInitiated() override {}
		void OnIndividualDownLoadComplete(const char *,
						  const std::string &,
						  const std::string &,
						  CSL::FileDownloadStatus,
						  const std::string &) override {}

		void OnDownLoadProcessComplete(CSL::FileDownloadStatus status) override {}

		// -----------------------------------------------------------------------------
		//                          UPLOAD EVENTS
		// -----------------------------------------------------------------------------
		
		void OnUploadProcessInitiated() override {}

		void OnIndividualUploadComplete(const char *,
						const std::string &,
						const std::string &,
						CSL::FileUploadStatus,
						const std::string &) override {}

		void OnUploadProcessComplete(CSL::FileUploadStatus) override {}

		bool CheckToOverwriteExistingFile() override { return false; };

		// -----------------------------------------------------------------------------
		//                          UTLITIY EVENTS
		// -----------------------------------------------------------------------------
		
		bool Progress(std::streamsize, std::streamsize) override { return false; }

		void Progress(const char *) override {}

		void OpenURL(const char *) override {}
#if defined (BRICSYS_ENABLE) || defined (BRICSYS_OAUTH2_ENABLE)
		std::string GetUserNameChoice(const std::vector<std::string>&) override { return {}; }
#endif

	};
}
#endif // __HEXAGON_ORION_CLOUD_ABSTRACT_PROGRESS_H__
