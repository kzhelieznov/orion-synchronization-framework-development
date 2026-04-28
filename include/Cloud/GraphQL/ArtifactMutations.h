//------------------------------------------------------------
// Name: ArtifactMutations.h
//
// Description: ArtifactMutations header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_ARTIFACT_MUTATIONS_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_ARTIFACT_MUTATIONS_H__

namespace Hexagon::Orion::Cloud::GraphQL::Mutation
{
	const std::string kCreateDummyArtifactMutation = R"(
	mutation CreateAsset($groupedAssetId: ID!) {
		createMutation: createArtifact(
			       params: {groupedAssetId: $groupedAssetId, dataCategory: POINT_CLOUD, savedFormat: LWPO}
			       ) {
			... on ArtifactOutputV2 {
				id
			}
			... on ArtifactErrorAssetVersionNotFoundOutput {
				__typename
				message
			}
			... on ArtifactErrorResourceAccessDeniedOutput {
				__typename
				message
			}
		}
	}
	)";

	const std::string kPatchArtifactMutation = R"(
	mutation patchArtifact($groupedAssetId: ID!, $artifactId: ID!, $filename: String!, $filePart: Int = 0) {
		patchArtifact(params: {groupedAssetId: $groupedAssetId, artifactId: $artifactId, filename: $filename, partSize: 1, filePart: $filePart}) {
			... on PatchArtifactOutput {
				__typename
				url
			}
			... on ArtifactErrorResourceNotFoundOutput {
				__typename
				message
			}
			... on ArtifactErrorAssetVersionNotFoundOutput {
				__typename
				message
			}
			... on ArtifactErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ArtifactErrorNotEnoughStorageOutput {
				__typename
				message
			}
		}
	}
	)";

	const std::string kCompleteUpload = R"(
	mutation completeUpload($artifactId: ID!, $filename: String!, $groupedAssetId: ID!, $filePart: Int = 0, $etag: String = "dummy") {
		completeUpload(params: {groupedAssetId: $groupedAssetId, artifactId: $artifactId, filename: $filename, parts: {filePart: $filePart, etag: $etag}}
			       ) {
			... on CompleteUploadOutput {
				__typename
				success
			}
			... on ArtifactErrorResourceNotFoundOutput {
				__typename
				message
			}
			... on ArtifactErrorAssetVersionNotFoundOutput {
				__typename
				message
			}
			... on ArtifactErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ArtifactErrorOperationNotAllowedOutput {
				__typename
				message
			}
		}
	})";
}
#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_ARTIFACT_MUTATIONS_H__
