//------------------------------------------------------------
// Name: ConfigurationManager.h
//
// Description: Header for ConfigurationManager class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CONFIGURATION_CONFIGURATION_MANAGER_H__
#define __HEXAGON_ORION_CONFIGURATION_CONFIGURATION_MANAGER_H__

#include "Base/Uuid.h"
#include "Cloud/Model/CloudScan.h"
#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>

namespace Hexagon::Orion::Configuration
{
	class ConfigurationManager
	{
	public:
		using Ptr = std::unique_ptr<ConfigurationManager>;
		~ConfigurationManager();

		static ConfigurationManager::Ptr Create();

		Base::Uuid GetCloudJob() const;
		Base::Uuid GetCurrentProjectId() const;
		std::filesystem::path GetCacheStoragePath() const;
		std::filesystem::path GetPersistentStoragePath() const;
		std::filesystem::path GetPersistentBinariesPath() const;

		std::filesystem::path GetIncomingBinariesPathForPointCloud(
			const Base::Uuid &scanRemoteId, const Cloud::Model::CloudScan::PointCloudContainerType pointCloudType
		) const;
		std::filesystem::path GetOutgoingBinariesPathForPointCloud(
			const Base::Uuid &scanRemoteId, const Cloud::Model::CloudScan::PointCloudContainerType pointCloudType
		) const;
		std::filesystem::path GetPersistentBinariesPathForPointCloud(
			const Base::Uuid &scanRemoteId, const Cloud::Model::CloudScan::PointCloudContainerType pointCloudType
		) const;

		void SetCloudJob(const Base::Uuid &cloudJobId);
		void SetCacheStoragePath(const std::filesystem::path &storagePath);
		void SetPersistentStoragePath(const std::filesystem::path &storagePath);
		void SetPersistentBinariesPath(const std::filesystem::path &binariesPath);

		int GetNumberOfRetries() const;
		void SetNumberOfRetries(int numberOfRetries);

		std::chrono::milliseconds GetRetryInterval() const;
		void SetRetryInterval(std::chrono::milliseconds interval);

	private:
		ConfigurationManager();

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};

} // namespace Hexagon::Orion::Configuration

#endif // __HEXAGON_ORION_CONFIGURATION_CONFIGURATION_MANAGER_H__
