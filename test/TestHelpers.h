//------------------------------------------------------------
// Name: TestHelpers.h
//
// Description: Test Helpers
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_TEST_HELPERS_H__
#define __HEXAGON_ORION_TEST_HELPERS_H__

#include <SynchronizationFramework.h>
#include <Cloud/Model/CacheManager.h>
#include <Cloud/Model/CloudSetup.h>
#include <Cloud/Model/CloudScan.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace Hexagon::Orion::Test::Helpers
{
	class CacheLocker
	{
	public:
		CacheLocker(bool commit) : m_commit(commit)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &cache = framework.GetCacheManager();
			cache.Lock();
		}

		~CacheLocker()
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &cache = framework.GetCacheManager();
			cache.Unlock(m_commit);
		}
	private:
		bool m_commit = false;
	};

	inline Cloud::Model::CloudSetup::Ptr CreateSetup(const std::string &name,
							 const Base::Uuid &parentJobId,
							 const std::string &ownerIdentifier)
	{
		auto setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetLocalId(Base::Uuid::Random());
		setup->SetOwner(ownerIdentifier);
		setup->SetRemoteId(ownerIdentifier, Base::Uuid::Random());
		setup->SetParentJobId(parentJobId);
		setup->SetName(name);
		setup->SetPosition({1.0, 1.0, 1.0});
		return setup;
	}

	inline Cloud::Model::CloudScan::Ptr CreateScan(const std::string &name,
						       const Base::Uuid &parentSetupId,
						       const std::string &ownerIdentifier)
	{
		auto scan = std::make_shared<Cloud::Model::CloudScan>();
		scan->SetLocalId(Base::Uuid::Random());
		scan->SetOwner(ownerIdentifier);
		scan->SetRemoteId(ownerIdentifier, Base::Uuid::Random());
		scan->SetName(name);
		scan->SetParentSetupId(parentSetupId);
		return scan;
	}

	inline std::string ReadTextFile(const std::filesystem::path &path)
	{
		std::ifstream input(path);
		if (!input.is_open())
		{
			throw std::runtime_error("Failed to open file: " + path.string());
		}

		std::stringstream buffer;
		buffer << input.rdbuf();
		return buffer.str();
	}
}

#endif // __HEXAGON_ORION_TEST_HELPERS_H__
