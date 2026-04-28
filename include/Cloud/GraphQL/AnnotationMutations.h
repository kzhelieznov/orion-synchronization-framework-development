//------------------------------------------------------------
// Name: AnnotationMutations.h
//
// Description: AnnotationMutations header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_ANNOTATION_MUTATIONS_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_ANNOTATION_MUTATIONS_H__

#include "AnnotationFragments.h"

namespace Hexagon::Orion::Cloud::GraphQL::Mutation
{
	const std::string kCreateLabelAnnotationMutation = R"(
	mutation CreateLabelAnnotation($parentId: ID!, $title: String!, $description: String = "", $links: [AnnotationLinkInput!] = [], $position: AnnotationPointInput = {x: 0.0, y: 0.0, z: 0.0}, $lookAt: AnnotationOrientationInput = {ref: {x: 0.0, y: 0.0, z: 0.0}, yaw: 1.0, roll: 1.0, pitch: 1.0, distance: 1.0}, $files: [AnnotationFileAttachmentInput!] = [], $categories: [AnnotationCategoryAssignmentInput!] = []) {
		createOrUpdateLabelAnnotation: createLabelAnnotationV2(createLabelAnnotationInput: {parentId: $parentId, title: $title, data: {position: $position, lookAt: $lookAt}, description: $description, links: $links, files: $files, categories: $categories}) {
			... on LabelAnnotationOutput {
				...LabelAnnotationFragment
			}
			... on AnnotationErrorOperationNotAllowedOutput {
				__typename
				message
			}
		}
	}
	)" + Query::kLabelAnnotationFragment + Query::kLabelAnnotationDataFragment + Query::kAnnotationCommonFragments;

	const std::string kCreateMeasurementAnnotation = R"(
	mutation CreateMeasurementAnnotation($parentId: ID!, $title: String!, $description: String = "", $points: [AnnotationPointInput!] = {x: 0.0, y: 0.0, z: 0.0}, $measurementType: MeasurementAnnotationEnum = AREA, $lookAt: AnnotationOrientationInput = {distance: 1.0, pitch: 1.0, roll: 1.0, yaw: 1.0, ref: {x: 0.0, y: 0.0, z: 0.0}}, $files: [AnnotationFileAttachmentInput!] = {fileName: "", id: ""}, $links: [AnnotationLinkInput!] = {link: ""}, $categories: [AnnotationCategoryAssignmentInput!] = {categoryId: "", value: ""}) {
		createOrUpdateMeasurementAnnotation: createMeasurementAnnotationV2(createMeasurementAnnotationInput: {parentId: $parentId, title: $title, description: $description, data: {measurementType: $measurementType, points: $points, lookAt: $lookAt}, files: $files, links: $links, categories: $categories}) {
			... on MeasurementAnnotationOutput {
				...MeasurementAnnotationFragment
			}
			... on AnnotationErrorOperationNotAllowedOutput {
				__typename
				message
			}
		}
	}
	)" + Query::kMeasurementAnnotationFragment + Query::kMeasurementAnnotationDataFragment + Query::kAnnotationCommonFragments;

	const std::string kCreateLimitBoxAnnotation = R"(
	mutation CreateLimitBoxAnnotation($parentId: ID!, $title: String!, $description: String = "", $lookAt: AnnotationOrientationInput = {ref: {x: 0.0, y: 0.0, z: 0.0}, distance: 1.0, pitch: 1.0, roll: 1.0, yaw: 1.0}, $maxX: Float = 0.0, $maxY: Float = 0.0, $maxZ: Float = 0.0, $minX: Float = 0.0, $minY: Float = 0.0, $minZ: Float = 0.0, $offset: AnnotationPointInput = {x: 0.0, y: 0.0, z: 0.0}, $rotation: AnnotationRotationInput = {x: 0.0, y: 0.0, z: 0.0}, $files: [AnnotationFileAttachmentInput!] = {fileName: "", id: ""}, $links: [AnnotationLinkInput!] = {link: ""}, $categories: [AnnotationCategoryAssignmentInput!] = {categoryId: "", value: ""}) {
		createOrUpdateLimitingBoxAnnotation: createLimitingBoxAnnotationV2(createLimitingBoxAnnotationInput: {parentId: $parentId, title: $title, data: {lookAt: $lookAt, maxX: $maxX, maxY: $maxY, maxZ: $maxZ, minY: $minY, minZ: $minZ, minX: $minX, offset: $offset, rotation: $rotation}, description: $description, files: $files, links: $links, categories: $categories}) {
			... on LimitingBoxAnnotationOutput {
				...LimitingBoxAnnotationFragment
			}
			... on AnnotationErrorOperationNotAllowedOutput {
				__typename
				message
			}
		}
	}
	)" + Query::kLimitingBoxAnnotationFragment + Query::kLimitingBoxAnnotationDataFragment + Query::kAnnotationCommonFragments;

	const std::string kUpdateLabelAnnotation = R"(
	mutation UpdateLabelAnnotation($annotationId: ID!, $title: String!, $description: String = "", $links: [AnnotationLinkInput!] = {link: ""}, $position: AnnotationPointInput = {x: 0.0, y: 0.0, z: 0.0}, $lookAt: AnnotationOrientationInput = {ref: {x: 0.0, y: 0.0, z: 0.0}, yaw: 1.0, roll: 1.0, pitch: 1.0, distance: 1.0}, $files: [AnnotationFileAttachmentInput!] = {fileName: "", id: ""}, $categories: [AnnotationCategoryAssignmentInput!] = {categoryId: "", value: ""}) {
		createOrUpdateLabelAnnotation: updateLabelAnnotationV2(updateLabelAnnotationInput: {annotationId: $annotationId, title: $title, data: {position: $position, lookAt: $lookAt}, description: $description, links: $links, files: $files, categories: $categories}) {
			... on LabelAnnotationOutput {
				...LabelAnnotationFragment
			}
			... on AnnotationErrorOperationNotAllowedOutput {
				__typename
				message
			}
		}
	}
	)" + Query::kLabelAnnotationFragment + Query::kLabelAnnotationDataFragment + Query::kAnnotationCommonFragments;

	const std::string kUpdateMeasurementAnnotation = R"(
	mutation UpdateMeasurementAnnotation($annotationId: ID!, $title: String!, $description: String = "", $points: [AnnotationPointInput!] = {x: 0.0, y: 0.0, z: 0.0}, $measurementType: MeasurementAnnotationEnum = AREA, $lookAt: AnnotationOrientationInput = {distance: 1.0, pitch: 1.0, roll: 1.0, yaw: 1.0, ref: {x: 0.0, y: 0.0, z: 0.0}}, $files: [AnnotationFileAttachmentInput!] = {fileName: "", id: ""}, $links: [AnnotationLinkInput!] = {link: ""}, $categories: [AnnotationCategoryAssignmentInput!] = {categoryId: "", value: ""}) {
		createOrUpdateMeasurementAnnotation: updateMeasurementAnnotationV2(updateMeasurementAnnotationInput: {annotationId: $annotationId, title: $title, description: $description, data: {measurementType: $measurementType, points: $points, lookAt: $lookAt}, files: $files, links: $links, categories: $categories}) {
			... on MeasurementAnnotationOutput {
				...MeasurementAnnotationFragment
			}
			... on AnnotationErrorOperationNotAllowedOutput {
				__typename
				message
			}
		}
	}
	)" + Query::kMeasurementAnnotationFragment + Query::kMeasurementAnnotationDataFragment + Query::kAnnotationCommonFragments;

	const std::string kUpdateLimitBoxAnnotation = R"(
	mutation UpdateLimitBoxAnnotation($annotationId: ID!, $title: String!, $description: String = "", $lookAt: AnnotationOrientationInput = {ref: {x: 0.0, y: 0.0, z: 0.0}, distance: 1.0, pitch: 1.0, roll: 1.0, yaw: 1.0}, $maxX: Float = 0.0, $maxY: Float = 0.0, $maxZ: Float = 0.0, $minX: Float = 0.0, $minY: Float = 0.0, $minZ: Float = 0.0, $offset: AnnotationPointInput = {x: 0.0, y: 0.0, z: 0.0}, $rotation: AnnotationRotationInput = {x: 0.0, y: 0.0, z: 0.0}, $files: [AnnotationFileAttachmentInput!] = {fileName: "", id: ""}, $links: [AnnotationLinkInput!] = {link: ""}, $categories: [AnnotationCategoryAssignmentInput!] = {categoryId: "", value: ""}) {
		createOrUpdateLimitingBoxAnnotation: updateLimitingBoxAnnotationV2(updateLimitingBoxAnnotationInput: {annotationId: $annotationId, title: $title, data: {lookAt: $lookAt, maxX: $maxX, maxY: $maxY, maxZ: $maxZ, minY: $minY, minZ: $minZ, minX: $minX, offset: $offset, rotation: $rotation}, description: $description, files: $files, links: $links, categories: $categories}) {
			... on LimitingBoxAnnotationOutput {
				...LimitingBoxAnnotationFragment
			}
			... on AnnotationErrorOperationNotAllowedOutput {
				__typename
				message
			}
		}
	}
	)" + Query::kLimitingBoxAnnotationFragment + Query::kLimitingBoxAnnotationDataFragment + Query::kAnnotationCommonFragments;

	const std::string kDeleteAnnotation = R"(
	mutation DeleteAnnotation($annotationId: ID!) {
		deleteMutation: deleteAnnotationV2(annotationId: $annotationId) {
			... on DeleteAnnotationOutput {
				__typename
				success
			}
			... on AnnotationErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on AnnotationErrorEntityNotFoundOutput {
				__typename
				message
			}
		}
	}
	)";

	const std::string kCreateAnnotationCategory = R"(
	mutation CreateAnnotationCategory($projectId: ID!, $name: String!, $priority: Int!, $values: [AnnotationCategoryPredefinedValueInput!]!) {
		createOrUpdateCategory: createAnnotationCategoryPredefinedList(annotationCategory: {projectId: $projectId, name: $name, priority: $priority, values: $values}) {
			... on AnnotationCategoryPredefinedListOutput {
				...AnnotationCategoryPredefinedListOutputFragment
			}
			... on ErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on ErrorDuplicateNameOutput {
				__typename
				message
			}
		}
	}
	)" + Query::kAnnotationCategoryPredefinedListOutputFragment;

	const std::string kCreateAnnotationLabel = R"(
	mutation CreateAnnotationLabel($name: String!, $priority: Int!, $projectId: ID!) {
		createOrUpdateLabel: createAnnotationTextCategory(createAnnotationTextCategoryInput: {projectId: $projectId, name: $name, priority: $priority}) {
			... on AnnotationTextCategoryOutput {
				...AnnotationTextCategoryOutputFragment
			}
			... on ErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on ErrorDuplicateNameOutput {
				__typename
				message
			}
		}
	}
	)" + Query::kAnnotationTextCategoryOutputFragment;

	const std::string kUpdateAnnotationCategory = R"(
	mutation UpdateAnnotationCategory($id: ID!, $name: String!, $priority: Int!, $values: [AnnotationCategoryPredefinedValueInput!]!) {
		createOrUpdateCategory: updateAnnotationCategoryPredefinedList(annotationCategory: {id: $id, name: $name, values: $values, priority: $priority}) {
			... on AnnotationCategoryPredefinedListOutput {
				...AnnotationCategoryPredefinedListOutputFragment
			}
			... on ErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on ErrorResourceNotFoundOutput {
				__typename
				message
			}
			... on ErrorDuplicateNameOutput {
				__typename
				message
			}
		}
	}
	)" + Query::kAnnotationCategoryPredefinedListOutputFragment;

	const std::string kUpdateAnnotationLabel = R"(
	mutation UpdateAnnotationLabel($id: ID!, $name: String!, $priority: Int!) {
		createOrUpdateLabel: updateAnnotationTextCategory(updateAnnotationTextCategoryInput: {id: $id, name: $name, priority: $priority}) {
			... on AnnotationTextCategoryOutput {
				...AnnotationTextCategoryOutputFragment
			}
			... on ErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on ErrorResourceNotFoundOutput {
				__typename
				message
			}
			... on ErrorDuplicateNameOutput {
				__typename
				message
			}
		}
	}
	)" + Query::kAnnotationTextCategoryOutputFragment;

	const std::string kDeleteAnnotationCategory = R"(
	mutation DeleteCategory($categoryId: ID!) {
		deleteWithIdResult: deleteAnnotationCategory(categoryId: $categoryId) {
			... on DeleteOperationOutput {
				id
			}
			... on ErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on ErrorResourceNotFoundOutput {
				__typename
				message
			}
		}
	}
	)";
}
#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_ANNOTATION_MUTATIONS_H__
