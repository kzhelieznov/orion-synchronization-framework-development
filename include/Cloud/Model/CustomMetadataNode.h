//------------------------------------------------------------
// Name: CustomMetadataNode.h
//
// Description: Header for CustomMetadataNode class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_CUSTOM_METADATA_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CUSTOM_METADATA_NODE_H__

#include "Node.h"
#include <string>

namespace Hexagon::Orion::Cloud::Model
{
	class CustomMetadataNode : public Node
	{
	public:
		using Ptr = std::unique_ptr<CustomMetadataNode>;
		~CustomMetadataNode() = default;

		static Ptr Create()
		{
			return Ptr(new CustomMetadataNode());
		}

		Node::Ptr Clone() override
		{
			auto newNode = CustomMetadataNode::Create();
			CloneInternal(*newNode.get());
			return newNode;
		}

		const std::vector<std::uint8_t> &GetDocument() const
		{
			return m_document;
		}

		int GetVersion() const
		{
			return m_version;
		}

		const Base::Uuid &GetParentId() const
		{
			return m_parentId;
		}

		const std::string &GetParentType() const
		{
			return m_parentType;
		}

		void SetDocument(std::vector<std::uint8_t> &document)
		{
			m_document.swap(document);
		}

		void SetVersion(int version)
		{
			m_version = version;
		}

		void SetParentId(const Base::Uuid &parentId)
		{
			m_parentId = parentId;
		}

		void SetParentType(const std::string &parentType)
		{
			m_parentType = parentType;
		}
	protected:
		CustomMetadataNode()
		{
			SetType(NodeType::CustomMetadata);
		}
		void CloneInternal(Node &other) override
		{
			auto &otherNode = static_cast<CustomMetadataNode&>(other);
			otherNode.m_parentId = m_parentId;
			otherNode.m_parentType = m_parentType;
			otherNode.m_document.reserve(m_document.size());
			std::copy(m_document.begin(), m_document.end(), std::back_inserter(otherNode.m_document));
			otherNode.m_version = m_version;
			Node::CloneInternal(other);
		}
	private:
		CustomMetadataNode(const CustomMetadataNode&) = delete;
		CustomMetadataNode &operator=(const CustomMetadataNode&) = delete;

		std::vector<std::uint8_t> m_document;
		std::string m_parentType;
		int m_version;
		Base::Uuid m_parentId;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CUSTOM_METADATA_NODE_H__
