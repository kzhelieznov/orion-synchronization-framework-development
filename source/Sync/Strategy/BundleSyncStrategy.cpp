//------------------------------------------------------------
// Name: BundleSyncStrategy.cpp
//
// Description: BundleSyncStrategy class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Base/Uuid.h"
#include "Cloud/Model/CloudBundle.h"
#include "Sync/Strategy/BundleSyncStrategy.h"
#include "DataModel/DataTypes.h"
#include "Sync/Strategy/SetupSyncStrategy.h"
#include "Sync/SyncTransaction.h"
#include "Sync/TransactionObject/TransactionBundle.h"
#include "Sync/TransactionObject/TransactionJob.h"
#include "Sync/TransactionObject/TransactionObject.h"
#include "Sync/TransactionObject/TransactionSetup.h"

#include <memory>
#include <utility>
#include <vector>
#include <unordered_set>
#include <ranges>

namespace Hexagon::Orion::Sync
{
	namespace
	{
		class BundleLinkProcessor
		{
		public:
			using Link = Cloud::Model::CloudBundle::Link;

			struct LinkWrapper
			{
				Link m_link;
				Base::Uuid m_setupFrom;
				Base::Uuid m_setupTo;
			};

			struct LinkQueue
			{
				LinkQueue() {}	

				bool TryAdd(const Link &link)
				{
					if (m_isCircular)
					{
						return false;
					}

					if (m_links.empty())
					{
						m_links.push_back({
							.m_link = link,
							.m_setupFrom = link.m_setupFrom,
							.m_setupTo = link.m_setupTo
						});
						return true;
					}

					// Try append and prepend
					if (const auto &lastLink = m_links.back(); 
						lastLink.m_setupTo == link.m_setupFrom)
					{
						m_links.push_back({
							.m_link = link,
							.m_setupFrom = link.m_setupFrom,
							.m_setupTo = link.m_setupTo
						});
					}
					else if (lastLink.m_setupTo == link.m_setupTo)
					{
						m_links.push_back({
							.m_link = link,
							.m_setupFrom = link.m_setupTo,
							.m_setupTo = link.m_setupFrom
						});
					}
					else if(const auto &firstLink = m_links.front();
						firstLink.m_setupFrom == link.m_setupTo)
					{
						m_links.push_front({
							.m_link = link,
							.m_setupFrom = link.m_setupFrom,
							.m_setupTo = link.m_setupTo
						});
					}
					else if(firstLink.m_setupFrom == link.m_setupFrom)
					{
						m_links.push_front({
							.m_link = link,
							.m_setupFrom = link.m_setupTo,
							.m_setupTo = link.m_setupFrom
						});
					}
					else 
					{
						return false;
					}

					const auto &firstLink = m_links.front(); 
					const auto &lastLink = m_links.back(); 
					if (firstLink.m_setupFrom == lastLink.m_setupTo)
					{
						m_isCircular = true;
					}

					return true;
				}

				std::vector<Link> GetLinks() const
				{
					auto range = m_links | std::views::transform([](const LinkWrapper &linkWrap){
						return linkWrap.m_link;
					});

					return std::vector(range.begin(), range.end());
				}

				bool Empty() const
				{
					return m_links.empty();
				}

				std::deque<LinkWrapper> m_links;
				bool m_isCircular = false;
			};

			static std::optional<BundleLinkProcessor> Create(SyncTransaction &transaction, TransactionBundle::Ptr transactionBundle)
			{
				const auto transactionParentJob = std::dynamic_pointer_cast<TransactionJob>(transactionBundle->GetParent());
				if (!transactionParentJob)
				{
					return std::nullopt;
				}

				return BundleLinkProcessor(transaction, transactionBundle, transactionParentJob);
			}

			void Process()
			{
				const auto linkQueues = CreateLinkQueues(GetFilteredLinks());

				if (linkQueues.empty())
				{
					m_transactionBundle->SetTransactionAction(TransactionObjectAction::Remove);

					// Reattach remaining setups to job
					for (const auto copiedChildren = m_transactionBundle->GetChildren(); const auto &transactionChild : copiedChildren)
					{
						const auto transactionSetup = std::dynamic_pointer_cast<TransactionSetup>(transactionChild);
						if (!transactionSetup)
						{
							continue;
						}

						AttachSetupToJob(transactionSetup);
					}
				}
				else if (linkQueues.size() == 1)
				{
					const auto newLinks = linkQueues[0].GetLinks();
					const auto oldLinks = m_transactionBundle->GetRelevantObject().GetLinks();

					if (!AreLinksSame(newLinks, oldLinks))
					{
						m_transactionBundle->ChangeRelevantObject(
							[&newLinks](Cloud::Model::CloudBundle &cloudBundle)
							{
								cloudBundle.ClearLinks();
								for (const auto &link : newLinks)
								{
									cloudBundle.AddLink(link);
								}
							}
						);
					}

					std::unordered_set<Base::Uuid> usedSetupIdSet;
					for (const auto &link : newLinks)
					{
						usedSetupIdSet.insert(link.m_setupFrom);
						usedSetupIdSet.insert(link.m_setupTo);
					}

					// Reattach not used setups to job
					for (const auto copiedChildren = m_transactionBundle->GetChildren(); const auto &transactionChild : copiedChildren)
					{
						const auto transactionSetup = std::dynamic_pointer_cast<TransactionSetup>(transactionChild);
						if (!transactionSetup || usedSetupIdSet.contains(transactionSetup->GetRelevantObject().GetOriginalId()))
						{
							continue;
						}

						AttachSetupToJob(transactionSetup);
					}
				}
				else
				{
					m_transactionBundle->SetTransactionAction(TransactionObjectAction::Remove);

					for (const auto &linkQueue : linkQueues)
					{
						const auto newTransactionBundle = m_transaction.CreateNewTransactionBundle(m_transactionParentJob);

						const auto links = linkQueue.GetLinks();
						for (size_t i = 0; const auto &link : links)
						{
							{
								auto transactionSetup = m_transaction.GetTransactionObjectByAnyId(link.m_setupFrom);
								if (!transactionSetup)
								{
									continue;
								}

								transactionSetup->AttachToParent(newTransactionBundle);
							}

							if (i + 1 == links.size())
							{
								auto transactionSetup = m_transaction.GetTransactionObjectByAnyId(link.m_setupTo);
								if (!transactionSetup)
								{
									continue;
								}

								transactionSetup->AttachToParent(newTransactionBundle);
							}

							newTransactionBundle->ChangeRelevantObject([&link](Cloud::Model::CloudBundle &relevantBundle) 
							{ 
								relevantBundle.AddLink(link); 
							});

							++i;
						}
					}

					// Reattach remaining setups to job
					for (const auto copiedChildren = m_transactionBundle->GetChildren(); const auto &transactionChild : copiedChildren)
					{
						const auto transactionSetup = std::dynamic_pointer_cast<TransactionSetup>(transactionChild);
						if (!transactionSetup)
						{
							continue;
						}

						AttachSetupToJob(transactionSetup);
					}
				}
			}

		private:
			BundleLinkProcessor(SyncTransaction &transaction, TransactionBundle::Ptr transactionBundle, TransactionJob::Ptr transactionParentJob)
				: m_transaction(transaction)
				, m_transactionBundle(transactionBundle)
				, m_transactionParentJob(transactionParentJob)
			{
			}

			std::vector<Link> GetFilteredLinks() const
			{
				const std::vector<Link> &rawLinks = m_transactionBundle->GetRelevantObject().GetLinks();
				std::vector<Link> filteredLinks;
				filteredLinks.reserve(rawLinks.size());

				auto idPairHash = [](const std::pair<Base::Uuid, Base::Uuid> &p) -> size_t
				{
					const size_t h1 = std::hash<Hexagon::Orion::Base::Uuid>{}(p.first);
					const size_t h2 = std::hash<Hexagon::Orion::Base::Uuid>{}(p.second);
					return h1 ^ (h2 << 1); 
				};
				std::unordered_set<std::pair<Base::Uuid, Base::Uuid>, decltype(idPairHash)> processedIdPairs(0, idPairHash);

				for (const auto &link : rawLinks)
				{
					if (processedIdPairs.contains(std::make_pair(link.m_setupFrom, link.m_setupTo)))
					{
						Base::Logger::Log(
							Base::LogLevel::Warning,
							"[BundleSyncStrategy] Duplicated link (%s->%s) in bundle %s(%s)",
							link.m_setupFrom.ToString(),
							link.m_setupTo.ToString(),
							m_transactionBundle->GetRelevantObject().GetName(),
							m_transactionBundle->GetRelevantObject().GetLocalId().ToString()
						);

						continue;
					}

					if (!IsSetupSuitable(link.m_setupFrom) || !IsSetupSuitable(link.m_setupTo))
					{
						continue;
					}

					processedIdPairs.emplace(link.m_setupFrom, link.m_setupTo);
					processedIdPairs.emplace(link.m_setupTo, link.m_setupFrom);
					filteredLinks.push_back(link);
				}

				return filteredLinks;
			}

			std::vector<LinkQueue> CreateLinkQueues(std::vector<Link> &&links) const
			{
				std::vector<LinkQueue> linkQueues = { LinkQueue() };
				while (!links.empty())
				{
					bool addedToQueue = false;

					auto it = links.begin();
					while (it != links.end())
					{
						const auto &link = *it;

						if (linkQueues.back().TryAdd(link))
						{
							it = links.erase(it);
							addedToQueue = true;
							continue;
						}

						++it;
					}

					if (links.empty())
					{
						break;
					}

					if (!addedToQueue)
					{
						linkQueues.push_back(LinkQueue());
					}
				}

				if (linkQueues.back().Empty())
				{
					linkQueues.pop_back();
				}

				return linkQueues;
			}

			void AttachSetupToJob(TransactionSetup::Ptr transactionSetup)
			{
				transactionSetup->AttachToParent(m_transactionParentJob);
				m_transaction.AddSyncStrategy(SetupSyncStrategy::Create(transactionSetup));
			}

			bool IsSetupSuitable(const Base::Uuid &setupId) const
			{
				const auto transactionSetup = m_transaction.GetTransactionObjectByAnyId(setupId);

				if (!transactionSetup || transactionSetup->GetRelevantObject().GetType() != DataModel::DataType::Setup)
				{
					return false;
				}
				if (transactionSetup->GetTransactionAction() == TransactionObjectAction::Remove)
				{
					return false;
				}
				if (transactionSetup->GetParent() != m_transactionBundle)
				{
					return false;
				}
				return true;
			}

			bool AreLinksSame(const std::vector<Link> &linksA, std::vector<Link> linksB /* implicit copy */) const
			{
				if (linksA.size() != linksB.size())
				{
					return false;
				}

				for (const auto &linkA : linksA)
				{
					const auto it = std::ranges::find_if(linksB, [&linkA](const Link &linkB) { return linkA.SameAs(linkB); });
					if (it == linksB.end()) 
					{
						return false;
					}
					linksB.erase(it);
				}
				
				return true;
			}

		private:
			SyncTransaction &m_transaction;
			TransactionBundle::Ptr m_transactionBundle;
			TransactionJob::Ptr m_transactionParentJob;
		};
	} // namespace

	struct BundleSyncStrategy::Impl
	{
		Impl(TransactionBundle::Ptr transactionBundle)
			: m_transactionBundle(transactionBundle)
		{
		}

		void RewriteLinkLocalIds(SyncTransaction &transaction, TransactionBundle &transactionBundle)
		{
			std::vector<Cloud::Model::CloudBundle::Link> outdatedLinks;
			std::vector<Cloud::Model::CloudBundle::Link> updatedLinks;
			const auto &links = transactionBundle.GetRelevantObject().GetLinks();
			outdatedLinks.reserve(links.size());
			updatedLinks.reserve(links.size());

			for (auto link : links)
			{
				auto transactionSetupFrom = transaction.GetTransactionObjectByAnyId(link.m_setupFrom);
				auto transactionSetupTo = transaction.GetTransactionObjectByAnyId(link.m_setupTo);

				// Invalid link
				if (!transactionSetupFrom || !transactionSetupTo)
				{
					outdatedLinks.push_back(link);
					continue;
				}

				// Up to date
				if (transactionSetupFrom->GetRelevantObject().GetOriginalId() == link.m_setupFrom &&
					transactionSetupTo->GetRelevantObject().GetOriginalId() == link.m_setupTo)
				{
					continue;
				}

				outdatedLinks.push_back(link);
				link.m_setupFrom = transactionSetupFrom->GetRelevantObject().GetOriginalId();
				link.m_setupTo = transactionSetupTo->GetRelevantObject().GetOriginalId();
				updatedLinks.push_back(link);
			}

			if (outdatedLinks.empty() && updatedLinks.empty())
			{
				return;
			}

			transactionBundle.ChangeRelevantObject(
				[&outdatedLinks, &updatedLinks](auto &bundle)
				{
					for (const auto &link : outdatedLinks)
					{
						Base::Logger::Log(
							Base::LogLevel::Debug,
							"[BundleSyncStrategy] Removing outdated link from {} to {}",
							link.m_setupFrom.ToString(),
							link.m_setupTo.ToString()
						);
						bundle.RemoveLink(link);
					}
					for (const auto &link : updatedLinks)
					{
						Base::Logger::Log(
							Base::LogLevel::Debug,
							"[BundleSyncStrategy] Adding updated link from {} to {}",
							link.m_setupFrom.ToString(),
							link.m_setupTo.ToString()
						);
						bundle.AddLink(link);
					}
				}, 
				TransactionObject::PolicySaveToCacheOnly
			);
		}

		void ProcessLinks(SyncTransaction &transaction, TransactionBundle::Ptr transactionBundle)
		{
			if (auto processor = BundleLinkProcessor::Create(transaction, transactionBundle))
			{
				processor->Process();
			}
		}

		void Sync(SyncTransaction &transaction, const SyncSettings &settings)
		{
			auto parentTransactionJob = std::dynamic_pointer_cast<TransactionJob>(m_transactionBundle->GetParent());

			if (m_transactionBundle->GetTransactionAction() == TransactionObjectAction::Remove)
			{
				if (const auto transactionParent = m_transactionBundle->GetParent())
				{
					transactionParent->SetTransactionAction(TransactionObjectAction::Save);
				}

				for (const auto &transactionChild : m_transactionBundle->GetChildren())
				{
					transactionChild->SetTransactionAction(TransactionObjectAction::Remove);
				}
			}
			else
			{
				RewriteLinkLocalIds(transaction, *m_transactionBundle);
				ProcessLinks(transaction, m_transactionBundle);
			}

			for (const auto &transactionChild : m_transactionBundle->GetChildren())
			{
				if (const auto transactionSetup = std::dynamic_pointer_cast<TransactionSetup>(transactionChild))
				{
					transaction.AddSyncStrategy(SetupSyncStrategy::Create(transactionSetup));
				}
			}
		}

	private:
		TransactionBundle::Ptr m_transactionBundle;
	};

	BundleSyncStrategy::BundleSyncStrategy(TransactionBundle::Ptr transactionBundle)
		: m_pImpl(std::make_unique<Impl>(transactionBundle))
	{
	}

	BundleSyncStrategy::~BundleSyncStrategy() = default;

	BundleSyncStrategy::Ptr BundleSyncStrategy::Create(TransactionBundle::Ptr transactionBundle)
	{
		return Ptr(new BundleSyncStrategy(transactionBundle));
	}

	void BundleSyncStrategy::Sync(SyncTransaction &transaction, const SyncSettings &settings)
	{
		m_pImpl->Sync(transaction, settings);
	}
}

