//------------------------------------------------------------
// Name: CloudBundle.h
//
// Description: Header for CloudBundle class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_CLOUD_BUNDLE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CLOUD_BUNDLE_H__

#include "CloudObject.h"
#include "Helpers/MathTypes.h"
#include "ThumbnailProperties.h"

#include <memory>
#include <vector>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudBundle : public CloudObject
	{
	public:
		struct Link
		{
			enum class Type
			{
				ICPChecked,
				Manual,
				TargetToTarget,
				TraverseLeg
			};

			Base::Uuid m_setupFrom;
			Base::Uuid m_setupTo;
			Type m_linkType;
			double m_quality;
			Helpers::Math::Matrix4d m_offset;
			bool m_locked;

			bool SameAs(const Link &otherLink) const;
		};

		using Links = std::vector<Link>;

		using Ptr = std::shared_ptr<CloudBundle>;
		using CPtr = std::shared_ptr<const CloudBundle>;

		CloudBundle();

		const std::vector<Base::Uuid> &GetSetupIds() const
		{
			return m_setupIds;
		}

		const Base::Uuid &GetParentJobId() const
		{
			return m_jobId;
		}

		const Links &GetLinks() const
		{
			return m_links;
		}

		bool GetRequiresAdjustment() const
		{
			return m_requiresAdjustment;
		}

		const ThumbnailProperties &GetThumbnailProperties() const
		{
			return m_thumbnailProperties;
		}

		void SetParentJobId(const Base::Uuid &jobId)
		{
			m_jobId = jobId;
		}

		void AddSetup(const Base::Uuid &setupId)
		{
			if (std::find(m_setupIds.cbegin(), m_setupIds.cend(), setupId) == m_setupIds.cend())
			{
				m_setupIds.emplace_back(setupId);
			}
		}

		void RemoveSetup(const Base::Uuid &setupId)
		{
			Erase(m_setupIds, setupId);
		}

		void ClearSetups()
		{
			m_setupIds.clear();
		}

		void AddLink(const Link &link)
		{
			m_links.emplace_back(link);
		}

		void RemoveLink(const Link &link)
		{
			auto it = std::remove_if(m_links.begin(), m_links.end(),
				[&link](const Link &l) {
					return l.m_setupFrom == link.m_setupFrom && l.m_setupTo == link.m_setupTo;
				});
			m_links.erase(it, m_links.end());
		}

		void ClearLinks()
		{
			m_links.clear();
		}

		void SetRequiresAdjustment(bool requiresAdjustment)
		{
			m_requiresAdjustment = requiresAdjustment;
		}

		void SetThumbnailProperties(const ThumbnailProperties &properties)
		{
			m_thumbnailProperties = properties;
		}

		static Ptr Load(const Base::Uuid &objectId);
		bool Load() override;
		bool LoadFromNode(const Node &node) override;
		LoadedObjects DeepLoad() override;
		bool Store() override;
		bool Remove() override;

		CloudObject::Ptr Clone() override
		{
			auto newBundle = std::make_shared<CloudBundle>();
			CloneInternal(newBundle);
			return newBundle;
		}

	protected:
		void CloneInternal(CloudObject::Ptr object) override
		{
			CloudObject::CloneInternal(object);
			auto newBundle = std::static_pointer_cast<CloudBundle>(object);
			newBundle->m_setupIds = m_setupIds;
			newBundle->m_links = m_links;
			newBundle->m_jobId = m_jobId;
			newBundle->m_requiresAdjustment = m_requiresAdjustment;
			newBundle->m_thumbnailProperties = m_thumbnailProperties;
		}

	private:
		CloudBundle(const CloudBundle &) = delete;
		CloudBundle &operator=(const CloudBundle &) = delete;

		std::vector<Base::Uuid> m_setupIds;
		std::vector<Link> m_links;
		ThumbnailProperties m_thumbnailProperties;
		Base::Uuid m_jobId;
		bool m_requiresAdjustment;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CLOUD_BUNDLE_H__
