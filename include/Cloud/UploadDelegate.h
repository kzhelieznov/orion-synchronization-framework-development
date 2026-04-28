//------------------------------------------------------------
// Name: UploadDelegate.h
//
// Description: Header for UploadDelegate class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_UPLOAD_DELEGATE_H__
#define __HEXAGON_ORION_CLOUD_UPLOAD_DELEGATE_H__

#include "Base/Uuid.h"
#include "Event/Event.h"
#include "IUploadStrategy.h"

#include <filesystem>
#include <memory>

namespace Hexagon::Orion::Cloud
{
	class UploadDelegate
	{
	public:
		using Ptr = std::shared_ptr<UploadDelegate>;
		using UploadedFileData = std::tuple<std::string, Base::Uuid, Base::Uuid>;
		~UploadDelegate();

		static Ptr Create(IUploadStrategy::Ptr uploadStrategy,
				  const Base::Uuid &assetFolderId,
				  const std::vector<std::filesystem::path> &files,
				  const Base::Uuid &assetId = Base::Uuid::Null());

		void Start();
		void Cancel();
		bool HasError() const;

		Event::Event<UploadDelegate, void(std::vector<UploadedFileData> &&)> UploadCompleted;
		Event::Event<UploadDelegate, void(std::string)> UploadError;
		Event::Event<UploadDelegate, void(void)> UploadStarted;
		Event::Event<UploadDelegate, void(void)> UploadCanceled;
	private:
		UploadDelegate(IUploadStrategy::Ptr uploadStrategy,
			       const Base::Uuid &assetFolderId,
			       const std::vector<std::filesystem::path> &files,
			       const Base::Uuid &assetId);
		UploadDelegate(const UploadDelegate&) = delete;
		UploadDelegate &operator=(const UploadDelegate&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_UPLOAD_DELEGATE_H__
