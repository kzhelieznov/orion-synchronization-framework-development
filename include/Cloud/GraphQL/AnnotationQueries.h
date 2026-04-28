//------------------------------------------------------------
// Name: AnnotationQueries.h
//
// Description: AnnotationQueries header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_ANNOTATION_QUERIES_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_ANNOTATION_QUERIES_H__

#include "AnnotationFragments.h"

namespace Hexagon::Orion::Cloud::GraphQL::Query
{
	const std::string kGetAnnotationCategories = R"(
	query GetAnnotationCategories($projectId: ID!) {
		annotationCategories(projectId: $projectId) {
			... on AnnotationCategoriesOutput {
				__typename
				categories {
					id
					name
					priority
					... on AnnotationTextCategoryOutput {
						...AnnotationTextCategoryOutputFragment
					}
					... on AnnotationCategoryPredefinedListOutput {
						...AnnotationCategoryPredefinedListOutputFragment
					}
				}
			}
			... on ErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ErrorResourceNotFoundOutput {
				__typename
				message
			}
		}
	}
	)" + kAnnotationTextCategoryOutputFragment + kAnnotationCategoryPredefinedListOutputFragment;
}

#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_ANNOTATION_QUERIES_H__
