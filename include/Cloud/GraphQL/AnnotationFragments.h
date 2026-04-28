//------------------------------------------------------------
// Name: AnnotationFragments.h
//
// Description: AnnotationFragments header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_ANNOTATION_FRAGMENTS_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_ANNOTATION_FRAGMENTS_H__

namespace Hexagon::Orion::Cloud::GraphQL::Query
{
	const std::string kAnnotationTextCategoryOutputFragment = R"(
	fragment AnnotationTextCategoryOutputFragment on AnnotationTextCategoryOutput {
		id
		name
		priority
	}
 	)";

	const std::string kAnnotationCategoryPredefinedListOutputFragment = R"(
	fragment AnnotationCategoryPredefinedListOutputFragment on AnnotationCategoryPredefinedListOutput {
		id
		name
		priority
		values {
			color
			id
			value
		}
	}
	)";

	const std::string kAnnotationCommonFragments = R"(
	fragment CategoriesFragment on AnnotationCategoryAssignmentOutput {
		__typename
		categoryId
		categoryName
		color
		priority
		value
	}

	fragment CustomDocumentsFragment on CustomDocumentsOutput {
		contents {
			createdAt
			createdBy {
				id
			}
			document
			id
			originalId
			parentId
			parentType
			version
		}
	}

	fragment AnnotationOrientationFragment on AnnotationOrientationOutput {
		pitch
		distance
		ref {
			...AnnotationPointFragment
		}
		roll
		yaw
	}

	fragment AnnotationPointFragment on AnnotationPointOutput {
		x
		y
		z
	}

	fragment AnnotationFileAttachmentFragment on AnnotationFileAttachmentOutput {
		fileName
		id
		originalId
		mediaType
		path
		uploadUrl
		visualizablePath
	}
	)";

	const std::string kLabelAnnotationDataFragment = R"(
	fragment LabelAnnotationDataFragment on LabelAnnotationDataOutput {
		lookAt {
			...AnnotationOrientationFragment
		}
		position {
			...AnnotationPointFragment
		}
	}
 	)";

	const std::string kLimitingBoxAnnotationDataFragment = R"(
	fragment LimitingBoxAnnotationDataFragment on LimitingBoxAnnotationDataOutput {
		lookAt {
			...AnnotationOrientationFragment
		}
		maxX
		maxY
		maxZ
		minX
		minY
		minZ
		offset {
			...AnnotationPointFragment
		}
		rotation {
			x
			y
			z
		}
	}
	)";

	const std::string kMeasurementAnnotationDataFragment = R"(
	fragment MeasurementAnnotationDataFragment on MeasurementAnnotationDataOutput {
		lookAt {
			...AnnotationOrientationFragment
		}
		measurementType
		points {
			...AnnotationPointFragment
		}
	}
 	)";

	const std::string kLabelAnnotationFragment = R"(
	fragment LabelAnnotationFragment on LabelAnnotationOutput {
		id
		originalId
		modifiedAt
		categories {
			...CategoriesFragment
		}
		createdAt
		createdBy {
			id
		}
		customDocuments {
			...CustomDocumentsFragment
		}
		data {
			...LabelAnnotationDataFragment
		}
		description
		files {
			...AnnotationFileAttachmentFragment
		}
		links {
			link
		}
		modifiedBy {
			id
		}
		thumbnailPath
		title
	}
	)";

	const std::string kLimitingBoxAnnotationFragment = R"(
	fragment LimitingBoxAnnotationFragment on LimitingBoxAnnotationOutput {
		id
		originalId
		modifiedAt
		categories {
			...CategoriesFragment
		}
		createdAt
		createdBy {
			id
		}
		customDocuments {
			...CustomDocumentsFragment
		}
		data {
			...LimitingBoxAnnotationDataFragment
		}
		description
		files {
			...AnnotationFileAttachmentFragment
		}
		links {
			link
		}
		modifiedBy {
			id
		}
		thumbnailPath
		title
	}
	)";

	const std::string kMeasurementAnnotationFragment = R"(
	fragment MeasurementAnnotationFragment on MeasurementAnnotationOutput {
		id
		originalId
		modifiedAt
		categories {
			...CategoriesFragment
		}
		createdAt
		createdBy {
			id
		}
		customDocuments {
			...CustomDocumentsFragment
		}
		data {
			...MeasurementAnnotationDataFragment
		}
		description
		files {
			...AnnotationFileAttachmentFragment
		}
		links {
			link
		}
		modifiedBy {
			id
		}
		thumbnailPath
		title
	}
	)";

	const std::string kAnnotationFragment = R"(
	fragment AnnotationFragment on AnnotationsOutput {
		labelAnnotations {
			...LabelAnnotationFragment
		}
		limitingBoxAnnotations {
			...LimitingBoxAnnotationFragment
		}
		measurementAnnotations {
			...MeasurementAnnotationFragment
		}
	}
	)"
	+ kLabelAnnotationFragment
	+ kLimitingBoxAnnotationFragment
	+ kMeasurementAnnotationFragment
	+ kLabelAnnotationDataFragment
	+ kLimitingBoxAnnotationDataFragment
	+ kMeasurementAnnotationDataFragment
	+ kAnnotationCommonFragments;

}
#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_ANNOTATION_FRAGMENTS_H__
