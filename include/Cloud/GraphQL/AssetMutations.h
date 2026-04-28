//------------------------------------------------------------
// Name: AssetMutations.h
//
// Description: AssetMutations header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_ASSET_MUTATIONS_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_ASSET_MUTATIONS_H__

namespace Hexagon::Orion::Cloud::GraphQL::Mutation
{
	const std::string kCreateAssetMutation = R"(
	mutation CreateAsset($folderId: ID!, $name: String!) {
		createMutation: createAssetV3(params: {folderId: $folderId, name: $name}) {
			... on GroupedAssetOutput {
				id
				name
				modifiedAt
			}
			... on AssetErrorDuplicateNameOutput {
				__typename
				message
			}
			... on AssetErrorNameTwoDotsInRowOutput {
				__typename
				message
			}
			... on AssetErrorNameTrailingDotOutput {
				__typename
				message
			}
			... on AssetErrorNameLeadingOrTrailingSpaceOutput {
				__typename
				message
			}
			... on AssetErrorNameForwardSlashOutput {
				__typename
				message
			}
			... on AssetErrorNameForbiddenOutput {
				__typename
				message
			}
			... on AssetErrorNameBlankOutput {
				__typename
				message
			}
			... on AssetErrorNameBlacklistedCharactersOutput {
				__typename
				message
			}
			... on AssetErrorTooManyRequestsOutput {
				__typename
				message
			}
			... on AssetErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on AssetErrorOperationNotAllowedOutput {
				__typename
				message
			}
		}
	})";


	const std::string kDeleteAssetMutation = R"(
	mutation DeleteAsset($groupedAssetId: ID!) {
		deleteMutation: deleteAssetV2(groupedAssetId: $groupedAssetId) {
			... on DeleteAssetOutput {
				success
			}
			... on AssetErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on AssetErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on AssetErrorTooManyRequestsOutput {
				__typename
				message
			}
			... on AssetErrorResourceNotFoundOutput {
				__typename
				message
			}
		}
	})";
}
#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_ASSET_MUTATIONS_H__
