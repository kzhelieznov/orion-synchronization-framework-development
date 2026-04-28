//------------------------------------------------------------
// Name: LockNode.h
//
// Description: Header for LockNode class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_LOCK_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_LOCK_NODE_H__

#include "Node.h"
#include <memory>
#include <set>

namespace Hexagon::Orion::Cloud::Model
{
	class LockNode : public Node
	{
	public:
		enum class OperationScope
		{
			Transformation,
			All
		};
		enum class OwnerRestriction
		{
			None,
			DefaultVersions,
			Full
		};

		using Ptr = std::unique_ptr<LockNode>;
		~LockNode() = default;

		static Ptr Create()
		{
			return Ptr(new LockNode);
		}

		Node::Ptr Clone() override
		{
			auto newNode = LockNode::Create();
			CloneInternal(*newNode.get());
			return newNode;
		}

		bool IsTransactionLock() const
		{
			return m_transactionLock;
		}

		const std::set<OperationScope> &GetOperationScopes() const
		{
			return m_operationScopes;
		}

		OwnerRestriction GetOwnerRestriction() const
		{
			return m_ownerRestriction;
		}

		Base::Uuid GetOwnerId() const
		{
			return m_ownerId;
		}

		void SetTransactionLock(bool transactionLock)
		{
			m_transactionLock = transactionLock;
		}

		void SetOperationScopes(std::set<OperationScope> &operationScopes)
		{
			m_operationScopes.swap(operationScopes);
		}

		void SetOwnerRestriction(OwnerRestriction ownerRestriction)
		{
			m_ownerRestriction = ownerRestriction;
		}

		void SetOwnerId(const Base::Uuid &ownerId)
		{
			m_ownerId = ownerId;
		}

	protected:
		LockNode()
		{
			SetType(NodeType::SceneLock);
		}

		void CloneInternal(Node &other) override
		{
			Node::CloneInternal(other);
			auto &lockNodeOther = static_cast<LockNode&>(other);
			lockNodeOther.m_transactionLock = m_transactionLock;
			lockNodeOther.m_operationScopes = m_operationScopes;
			lockNodeOther.m_ownerRestriction = m_ownerRestriction;
			lockNodeOther.m_ownerId = m_ownerId;
		}
	private:
		LockNode(const LockNode&) = delete;
		LockNode &operator=(const LockNode&) = delete;

		bool m_transactionLock;
		std::set<OperationScope> m_operationScopes;
		OwnerRestriction m_ownerRestriction;
		Base::Uuid m_ownerId;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_LOCK_NODE_H__
