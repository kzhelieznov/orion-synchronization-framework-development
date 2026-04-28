#include "Cloud/Model/CacheSnapshot.h"
#include "Cloud/Model/CacheStorage.h"
#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	struct CacheSnapshot::Impl
	{
		Impl(CacheStorage::Ptr cacheStorage)
			: m_cacheStorage(cacheStorage)
		{
		}

		std::shared_ptr<CloudObject> LookUp(const Base::Uuid &objectId) const
		{
			return m_cacheStorage->LookUp(objectId);
		}

		std::shared_ptr<CloudObject> LookUpByRemoteId(const Base::Uuid &remoteId) const
		{
			return m_cacheStorage->LookUpByRemoteId(remoteId);
		}

		Base::Uuid GetLocalIdByRemoteId(const Base::Uuid &remoteId) const
		{
			return m_cacheStorage->GetLocalIdByRemoteId(remoteId);
		}

	private:
		CacheStorage::Ptr m_cacheStorage;
	};

	CacheSnapshot::~CacheSnapshot() = default;

	std::shared_ptr<CloudObject> CacheSnapshot::LookUp(const Base::Uuid &objectId) const
	{
		return m_pImpl->LookUp(objectId);
	}

	std::shared_ptr<CloudObject> CacheSnapshot::LookUpByRemoteId(const Base::Uuid &remoteId) const
	{
		return m_pImpl->LookUpByRemoteId(remoteId);
	}

	Base::Uuid CacheSnapshot::GetLocalIdByRemoteId(const Base::Uuid &remoteId) const
	{
		return m_pImpl->GetLocalIdByRemoteId(remoteId);
	}

	CacheSnapshot::Ptr CacheSnapshot::Create(std::shared_ptr<CacheStorage> cacheStorage)
	{
		return Ptr(new CacheSnapshot(cacheStorage));
	}

	CacheSnapshot::CacheSnapshot(std::shared_ptr<CacheStorage> cacheStorage)
		: m_pImpl(std::make_unique<Impl>(cacheStorage))
	{
	}
} // namespace Hexagon::Orion::Cloud::Model
