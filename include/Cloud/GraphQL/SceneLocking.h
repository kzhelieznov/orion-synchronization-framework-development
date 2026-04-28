//------------------------------------------------------------
// Name: SceneLocking.h
//
// Description: SceneLocking fragments
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_LOCKING_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_LOCKING_H__

namespace Hexagon::Orion::Cloud::GraphQL
{

	const std::string kSceneLockOutputFragment = R"(
		fragment SceneLockOutputFragment on SceneLockOutput {
			id
			name
			transactionLock
			owner {
				id
			}
			operationScopes
			modifiedAt
			ownerRestriction
			sceneNodes {
				... on SceneErrorSceneNodeDoesNotExistOutput {
					__typename
					message
				}
				... on SceneLeafNodeOutput {
					__typename
					id
					name
					originalId
					cascadeModifiedAt
					modifiedAt
					defaultVersion
					customDocuments {
						...CustomDocumentsFragment
					}
				}
				... on SceneGroupNodeOutput {
					__typename
					id
					name
					originalId
					modifiedAt
					cascadeModifiedAt
					defaultVersion
					customDocuments {
						...CustomDocumentsFragment
					}
				}
				... on SceneRootNodeOutput {
					__typename
					id
					originalId
					modifiedAt
					cascadeModifiedAt
					defaultVersion
					customDocuments {
						...CustomDocumentsFragment
					}
				}
			}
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
)";

}
#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_LOCKING_H__
