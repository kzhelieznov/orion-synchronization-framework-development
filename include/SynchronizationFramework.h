//------------------------------------------------------------
// Name: SynchronizationFramework.h
//
// Description: Header for SynchronizationFramework class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_SYNCHRONIAZTION_FRAMEWORK_H__
#define __HEXAGON_ORION_SYNCHRONIAZTION_FRAMEWORK_H__

#include "Base/Logger.h"
#include "Base/Uuid.h"
#include <Cloud/IGraphQLManager.h>
#include <Cloud/ISessionManager.h>
#include <memory>
#include <filesystem>

namespace Hexagon::Orion
{
	namespace Configuration
	{
		class ConfigurationManager;
	}
	namespace Cloud
	{
		class CloudModelManager;
		namespace Model
		{
			class CacheManager;
		}
	}

	namespace Sync
	{
		class SyncManager;
	}

	struct RemoteInfo
	{
		Base::Uuid remoteId;
		std::string remoteName;
		std::string serialNumber;
		bool isActive;
	};

	class SynchronizationFramework
	{
	public:
		~SynchronizationFramework();

		static SynchronizationFramework &GetInstance();

		Configuration::ConfigurationManager &GetConfigurationManager();
		Cloud::Model::CacheManager &GetCacheManager();
		Cloud::IGraphQLManager &GetGraphQLManager();
		Cloud::ISessionManager &GetSessionManager();
		Sync::SyncManager &GetSyncManager();

		void OpenProject(const Base::Uuid &sceneId);
		void AttachJobs(const std::vector<RemoteInfo> &remoteJobs);
		const std::string &GetOwner() const;

		// FIXME: Do it in better way for mocking tests
		void SetGraphQLManager(Cloud::IGraphQLManager::Ptr &&graphQLManager);
		void SetSessionManager(Cloud::ISessionManager::Ptr &&sessionManager);

		void SetLogger(Base::ILogger::Ptr &&logger);

		// FIXME: Do not expose this function
		Base::Uuid CreateCollaborativeProject(const std::string &name);

	private:
		SynchronizationFramework();
		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};

}

#endif // __HEXAGON_ORION_SYNCHRONIAZTION_FRAMEWORK_H__
