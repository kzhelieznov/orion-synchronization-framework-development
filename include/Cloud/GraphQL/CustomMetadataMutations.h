//------------------------------------------------------------
// Name: CustomMetadataMutations.h
//
// Description: AssetMutations header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_CUSTOM_METADATA_MUTATIONS_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_CUSTOM_METADATA_MUTATIONS_H__

namespace Hexagon::Orion::Cloud::GraphQL::Mutation
{
	const std::string kCreateCustomDocumentMutation = R"(
	mutation CreateCustomDocument($parentId: ID!, $document: JSON!, $parentType: CustomDocumentParentTypeEnum!) {
		createCustomDocument(params: {parentId: $parentId, parentType: $parentType, document: $document}) {
			... on CustomDocumentOutput {
				id
				originalId
				createdAt
				parentId
				version
				parentType
			}
			... on ErrorOperationNotAllowedOutput {
				__typename
				message
			}
		}
	})";

	const std::string kUpdateCustomDocumentMutation = R"(
	mutation UpdateCustomDocument($id: ID!, $document: JSON!, $version: Int!) {
		updateCustomDocument(params: {id: $id, version: $version, document: $document}) {
			... on CustomDocumentOutput {
				id
				originalId
				createdAt
				parentId
				parentType
				version
			}
			... on ErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on ErrorResourceNotFoundOutput {
				__typename
				message
			}
			... on ErrorConcurrentModificationOutput {
				__typename
				message
			}
		}
	})";

	const std::string kDeleteCustomDocumentMutation = R"(
	mutation DeleteCustomDocument($customDocumentId: ID!) {
		deleteWithIdResult: deleteCustomDocument(customDocumentId: $customDocumentId) {
			... on DeleteOperationOutput {
				id
			}
			... on ErrorResourceNotFoundOutput {
				__typename
				message
			}
			... on ErrorOperationNotAllowedOutput {
				__typename
				message
			}
		}
	})";
}
#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_CUSTOM_METADATA_MUTATIONS_H__
