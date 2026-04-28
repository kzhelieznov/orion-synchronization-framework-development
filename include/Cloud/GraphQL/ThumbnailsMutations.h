//------------------------------------------------------------
// Name: ThumbnailsMutations.h
//
// Description: ThumbnailstMutations header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_THUMBNAILS_MUTATIONS_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_THUMBNAILS_MUTATIONS_H__

namespace Hexagon::Orion::Cloud::GraphQL::Mutation
{
	const std::string kCreateThumbnailMutation = R"(
	mutation CreateThumbnail($entityId: ID!, $entityType: EntityTypeEnum!) {
		createThumbnail(params: {entityId: $entityId, entityType: $entityType}) {
			... on CreateThumbnailOutput {
				id
				thumbnailLocation
				uploadUrl
				thumbnailSignatureValidUntil
			}
			... on ThumbnailErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on ThumbnailErrorResourceAccessDeniedOutput {
				__typename
				message
			}
		}
	})";

	const std::string kUploadThumbnailToAnnotationMutation = R"(
	mutation UploadThumbnailToAnnotation($annotationId: ID!) {
		uploadThumbnail: uploadThumbnailToAnnotationV2(annotationId: $annotationId) {
			... on AnnotationThumbnailOutput {
				__typename
				path
				uploadUrl
			}
			... on AnnotationErrorOperationNotAllowedOutput {
				__typename
				message
			}
		}
	})";

	const std::string kUploadThumbnailToProjectMutation = R"(
	mutation UploadThumbnailToProject($projectId: ID!) {
		uploadThumbnail:uploadThumbnailToProjectV2(params: {projectUUID: $projectId}) {
			... on ProjectThumbnailOutput {
				__typename
				path
				uploadUrl
			}
			... on ProjectErrorTooManyRequestsOutput {
				__typename
				message
			}
			... on ProjectErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on ProjectErrorResourceAccessDeniedOutput {
				__typename
				message
			}
		}
	})";

	const std::string kDeleteThumbnailMutation = R"(
	mutation DeleteThumbnail($thumbnailId: ID!) {
		deleteThumbnail(thumbnailId: $thumbnailId) {
			... on DeleteThumbnailOutput {
				__typename
				success
			}
			... on ThumbnailErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on ThumbnailErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ThumbnailErrorThumbnailNotFoundOutput {
				__typename
				message
			}
		}
	})";
}
#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_THUMBNAILS_MUTATIONS_H__
