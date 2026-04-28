//------------------------------------------------------------
// Name: ChangeDetectionQueries.h
//
// Description: ChangeDetectionQueries header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_CHANGE_DETECTION_QUERIES_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_CHANGE_DETECTION_QUERIES_H__

namespace Hexagon::Orion::Cloud::GraphQL::Query
{
	const std::string kModificationQuery = R"(
	query GetModificationTime($sceneId: ID!) {
		scene(params: {sceneId: $sceneId}) {
			... on SceneOutput {
				__typename
				id
				modifiedAt
				rootNode {
					...JobFragment
				}
			}
		}
	}

	fragment JobFragment on SceneRootNodeOutput {
		id
		originalId
		defaultVersion
		annotations {
			...AnnotationFragment
		}
		childNodes {
			...LeafFragment
			...SetupOrBundleFragment
		}
	}

	fragment AnnotationFragment on AnnotationsOutput {
		labelAnnotations {
			id
			originalId
			modifiedAt
		}
		limitingBoxAnnotations {
			id
			originalId
			modifiedAt
		}
		measurementAnnotations {
			id
			originalId
			modifiedAt
		}
	}

	fragment SetupOrBundleFragment on SceneGroupNodeOutput {
		id
		originalId
		defaultVersion
		modifiedAt
		annotations {
			...AnnotationFragment
		}
		childNodes {
			...LeafFragment
			...SetupFragment
		}
	}

	fragment SetupFragment on SceneGroupNodeOutput {
		id
		originalId
		defaultVersion
		modifiedAt
		annotations {
			...AnnotationFragment
		}
		childNodes {
			...LeafFragment
			...ScanFragment
		}
	}

	fragment ScanFragment on SceneGroupNodeOutput {
		id
		originalId
		defaultVersion
		modifiedAt
		annotations {
			...AnnotationFragment
		}
		childNodes {
			...LeafFragment
			... on SceneGroupNodeOutput {
				id
				originalId
				modifiedAt
			}
		}
	}

	fragment LeafFragment on SceneLeafNodeOutput {
		id
 		originalId
		defaultVersion
		modifiedAt
		annotations {
			...AnnotationFragment
		}
	}
	)";
}

#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_CHANGE_DETECTION_QUERIES_H__
