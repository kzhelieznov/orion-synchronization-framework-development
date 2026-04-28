//------------------------------------------------------------
// Name: ConfigurationManager.h
//
// Description: ConfigurationManager class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Configuration/ConfigurationManager.h"
#include "Cloud/IGraphQLManager.h"
#include "Cloud/Model/CloudScan.h"
#include "SynchronizationFramework.h"
#include <filesystem>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>

namespace Hexagon::Orion::Configuration
{
	namespace
	{
		constexpr auto kIncomingDirectoryName = "incoming";
		constexpr auto kOutgoingDirectoryName = "outgoing";

		std::filesystem::path PartialPathByPointCloudType(const Cloud::Model::CloudScan::PointCloudContainerType type)
		{
			switch (type)
			{
			case Cloud::Model::CloudScan::PointCloudContainerType::E57:
				return "e57";
			case Cloud::Model::CloudScan::PointCloudContainerType::RAW:
				return "raw";
			case Cloud::Model::CloudScan::PointCloudContainerType::LWPO:
				return "lwpo";
			case Cloud::Model::CloudScan::PointCloudContainerType::HSPC:
				return std::filesystem::path("hspc") / "lwpo";
			}
			return "";
		}
	} // namespace

	struct ConfigurationManager::Impl
	{
		Impl(ConfigurationManager &owner)
			: m_owner(owner)
		{
		}

		~Impl()
		{
		}

		Base::Uuid GetCloudJob() const
		{
			std::lock_guard lock(m_configurationMutex);
			return m_cloudJob;
		}

		Base::Uuid GetCurrentProjectId() const
		{
			std::lock_guard lock(m_configurationMutex);
			return m_currentProject;
		}

		std::filesystem::path GetCacheStoragePath() const
		{
			std::lock_guard lock(m_configurationMutex);
			return m_cacheStoragePath;
		}

		std::filesystem::path GetIncomingBinariesPath() const
		{
			std::lock_guard lock(m_configurationMutex);
			return m_cacheStoragePath / kIncomingDirectoryName;
		}

		std::filesystem::path GetOutgoingBinariesPath() const
		{
			std::lock_guard lock(m_configurationMutex);
			return m_cacheStoragePath / kOutgoingDirectoryName;
		}

		std::filesystem::path GetIncomingBinariesPathForPointCloud(
			const Base::Uuid &scanRemoteId, const Cloud::Model::CloudScan::PointCloudContainerType pointCloudType
		) const
		{
			std::lock_guard lock(m_configurationMutex);
			return m_cacheStoragePath / kIncomingDirectoryName / PartialPathByPointCloudType(pointCloudType) / scanRemoteId.ToString();
		}

		std::filesystem::path GetOutgoingBinariesPathForPointCloud(
			const Base::Uuid &scanRemoteId, const Cloud::Model::CloudScan::PointCloudContainerType pointCloudType
		) const
		{
			std::lock_guard lock(m_configurationMutex);
			return m_cacheStoragePath / kOutgoingDirectoryName / PartialPathByPointCloudType(pointCloudType) / scanRemoteId.ToString();
		}

		std::filesystem::path GetPersistentBinariesPathForPointCloud(
			const Base::Uuid &scanRemoteId, const Cloud::Model::CloudScan::PointCloudContainerType pointCloudType
		) const
		{
			std::lock_guard lock(m_configurationMutex);
			return m_persistentBinariesPath / PartialPathByPointCloudType(pointCloudType) / scanRemoteId.ToString();
		}

		void SetCacheStoragePath(const std::filesystem::path &storagePath)
		{
			std::lock_guard lock(m_configurationMutex);
			m_cacheStoragePath = storagePath;
		}

		void SetCloudJob(const Base::Uuid &cloudJobId)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();

			if (auto node = graphQLManager.GetProjectFromScene(cloudJobId))
			{
				if (node->GetType() != Cloud::Model::NodeType::Scene)
				{
					throw std::runtime_error("Can't get project ID for scene: " + cloudJobId.ToString());
				}

				const auto &children = node->GetChildren();
				if (children.size() != 1)
				{
					throw std::runtime_error("No project found");
				}

				std::lock_guard lock(m_configurationMutex);
				m_cloudJob = cloudJobId;
				m_currentProject = children[0]->GetId();
			}
			else
			{
				throw std::runtime_error("Can't get project ID for scene: " + cloudJobId.ToString());
			}
		}

		std::filesystem::path GetPersistentStoragePath() const
		{
			std::lock_guard lock(m_configurationMutex);
			return m_persistentStoragePath;
		}

		void SetPersistentStoragePath(const std::filesystem::path &storagePath)
		{
			std::lock_guard lock(m_configurationMutex);
			m_persistentStoragePath = storagePath;
		}

		int GetNumberOfRetries() const
		{
			std::lock_guard lock(m_configurationMutex);
			return m_numberOfRetries;
		}

		void SetNumberOfRetries(int numberOfRetries)
		{
			std::lock_guard lock(m_configurationMutex);
			m_numberOfRetries = numberOfRetries;
		}

		std::chrono::milliseconds GetRetryInterval() const
		{
			std::lock_guard lock(m_configurationMutex);
			return m_retryInterval;
		}

		void SetRetryInterval(std::chrono::milliseconds interval)
		{
			std::lock_guard lock(m_configurationMutex);
			m_retryInterval = interval;
		}

		std::filesystem::path GetPersistentBinariesPath() const
		{
			std::lock_guard lock(m_configurationMutex);
			return m_persistentBinariesPath;
		}

		void SetPersistentBinariesPath(const std::filesystem::path &binariesPath)
		{
			std::lock_guard lock(m_configurationMutex);
			m_persistentBinariesPath = binariesPath;
		}

	private:
		ConfigurationManager &m_owner;
		Base::Uuid m_activeJob;
		Base::Uuid m_currentProject;
		Base::Uuid m_cloudJob;
		std::filesystem::path m_cacheStoragePath;
		std::filesystem::path m_persistentStoragePath;

		int m_numberOfRetries = 3;
		std::chrono::milliseconds m_retryInterval{100};
		std::filesystem::path m_persistentBinariesPath;
		std::optional<Base::Uuid> m_projectOfInterest;
		mutable std::mutex m_configurationMutex;
	};

	ConfigurationManager::~ConfigurationManager() = default;
	ConfigurationManager::ConfigurationManager()
		: m_pImpl(std::make_unique<Impl>(*this))
	{
	}

	ConfigurationManager::Ptr ConfigurationManager::Create()
	{
		return Ptr(new ConfigurationManager);
	}

	Base::Uuid ConfigurationManager::GetCloudJob() const
	{
		return m_pImpl->GetCloudJob();
	}

	Base::Uuid ConfigurationManager::GetCurrentProjectId() const
	{
		return m_pImpl->GetCurrentProjectId();
	}

	std::filesystem::path ConfigurationManager::GetCacheStoragePath() const
	{
		return m_pImpl->GetCacheStoragePath();
	}

	void ConfigurationManager::SetCloudJob(const Base::Uuid &cloudJobId)
	{
		m_pImpl->SetCloudJob(cloudJobId);
	}

	void ConfigurationManager::SetCacheStoragePath(const std::filesystem::path &storagePath)
	{
		m_pImpl->SetCacheStoragePath(storagePath);
	}

	std::filesystem::path ConfigurationManager::GetPersistentStoragePath() const
	{
		return m_pImpl->GetPersistentStoragePath();
	}

	std::filesystem::path ConfigurationManager::GetPersistentBinariesPath() const
	{
		return m_pImpl->GetPersistentBinariesPath();
	}

	std::filesystem::path ConfigurationManager::GetIncomingBinariesPathForPointCloud(
		const Base::Uuid &scanRemoteId, const Cloud::Model::CloudScan::PointCloudContainerType pointCloudType
	) const
	{
		return m_pImpl->GetIncomingBinariesPathForPointCloud(scanRemoteId, pointCloudType);
	}

	std::filesystem::path ConfigurationManager::GetOutgoingBinariesPathForPointCloud(
		const Base::Uuid &scanRemoteId, const Cloud::Model::CloudScan::PointCloudContainerType pointCloudType
	) const
	{
		return m_pImpl->GetOutgoingBinariesPathForPointCloud(scanRemoteId, pointCloudType);
	}

	std::filesystem::path ConfigurationManager::GetPersistentBinariesPathForPointCloud(
		const Base::Uuid &scanRemoteId, const Cloud::Model::CloudScan::PointCloudContainerType pointCloudType
	) const
	{
		return m_pImpl->GetPersistentBinariesPathForPointCloud(scanRemoteId, pointCloudType);
	}

	void ConfigurationManager::SetPersistentStoragePath(const std::filesystem::path &storagePath)
	{
		m_pImpl->SetPersistentStoragePath(storagePath);
	}

	int ConfigurationManager::GetNumberOfRetries() const
	{
		return m_pImpl->GetNumberOfRetries();
	}

	void ConfigurationManager::SetNumberOfRetries(int numberOfRetries)
	{
		m_pImpl->SetNumberOfRetries(numberOfRetries);
	}

	std::chrono::milliseconds ConfigurationManager::GetRetryInterval() const
	{
		return m_pImpl->GetRetryInterval();
	}

	void ConfigurationManager::SetRetryInterval(std::chrono::milliseconds interval)
	{
		m_pImpl->SetRetryInterval(interval);
	}

	void ConfigurationManager::SetPersistentBinariesPath(const std::filesystem::path &binariesPath)
	{
		m_pImpl->SetPersistentBinariesPath(binariesPath);
	}

} // namespace Hexagon::Orion::Configuration
