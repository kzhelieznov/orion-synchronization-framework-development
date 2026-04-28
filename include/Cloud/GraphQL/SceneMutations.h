//------------------------------------------------------------
// Name: SceneMutations.h
//
// Description: SceneMutations header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_MUTATIONS_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_MUTATIONS_H__

namespace Hexagon::Orion::Cloud::GraphQL::Mutation
{
	const std::string kCreateSceneDataMutation = R"(
	mutation CreateSceneData($projectId: ID!, $name: String!) {
		createMutation: createScene(params: {projectId: $projectId, name: $name,  type: SWARM_SCANNING}) {
			... on SceneOutput {
				id
				name
				createdAt
				modifiedAt
				rootNode {
					id
					originalId
					defaultVersion
					lock {
						...SceneLockOutputFragment
					}
				}
			}
			... on SceneErrorResourceAccessDeniedOutput {
				message
			}
			... on ErrorResourceAccessDeniedOutput {
				message
			}
		}
	}
	fragment SceneLockOutputFragment on SceneLockOutput {
		id
		name
		transactionLock
		owner {
			id
		}
	}
	)";

	const std::string kCreateSceneGroupNodeMutation = R"(
	mutation CreateSceneGroupNode($parentNodeId: ID!, $name: String!, $transformation: SceneNodeTransformationInput = {}, $visible: Boolean = false) {
		createMutation: createSceneGroupNode(params: {parentNodeId: $parentNodeId, name: $name, visible: $visible, transformation: $transformation}) {
			... on SceneGroupNodeOutput {
				id
				originalId
				name
				createdAt
				cascadeModifiedAt
				modifiedAt
				defaultVersion
				lock {
 					...SceneLockOutputFragment
				}
			}
			... on SceneErrorBadParentTypeOutput {
				message
			}
			... on SceneErrorInvalidChildOutput {
				message
			}
			... on SceneErrorInvalidColorOutput {
				message
			}
			... on SceneErrorResourceAccessDeniedOutput {
				message
			}
			... on ErrorResourceAccessDeniedOutput {
				message
			}
			... on ErrorLockViolationOutput {
				message
			}
		}
	}
	fragment SceneLockOutputFragment on SceneLockOutput {
		id
		name
		transactionLock
		owner {
			id
		}
	}
	)";

	const std::string kCreateSceneLeafNodeMutation = R"(
	mutation CreateSceneLeafNode($parentNodeId: ID!, $name: String!, $groupedAssetId: ID!, $transformation: SceneNodeTransformationInput = {}, $visible: Boolean = false, $visibleArtifactIds: [ID!] = []) {
		createMutation: createSceneLeafNode(params: {parentNodeId: $parentNodeId, groupedAssetId: $groupedAssetId, name: $name, transformation: $transformation, visible: $visible, visibleArtifactIds: $visibleArtifactIds}) {
			... on SceneLeafNodeOutput {
				id
				originalId
				name
				createdAt
				modifiedAt
				cascadeModifiedAt
 				defaultVersion
 				lock {
 					...SceneLockOutputFragment
				}
			}
			... on SceneErrorBadParentTypeOutput {
				__typename
				message
			}
			... on SceneErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on SceneErrorGroupedAssetInDifferentProjectOutput {
				__typename
				message
			}
			... on SceneErrorArtifactNotInGroupedAssetOutput {
				__typename
				message
			}
			... on SceneErrorInvalidColorOutput {
				__typename
				message
			}
			... on ErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ErrorLockViolationOutput {
   				__typename
				message
			}
		}
	}
	fragment SceneLockOutputFragment on SceneLockOutput {
		id
		name
		transactionLock
		owner {
			id
		}
	})";

	const std::string kUpdateSceneMutation = R"(
	mutation UpdateScene($sceneId: ID!, $name: String!) {
		updateMutation: updateScene(params: {sceneId: $sceneId, name: $name}) {
			... on SceneOutput {
				id
				name
				createdAt
				modifiedAt
				rootNode {
					id
					originalId
					modifiedAt
					cascadeModifiedAt
 					defaultVersion
 					lock {
 						...SceneLockOutputFragment
					}
				}
			}
			... on SceneErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ErrorLockViolationOutput {
				__typename
				message
			}
		}
	}
	fragment SceneLockOutputFragment on SceneLockOutput {
		id
		name
		transactionLock
		owner {
			id
		}
	 })";

	const std::string kUpdateSceneGroupNodeMutation = R"(
	mutation UpdateSceneGroupNode($sceneId: ID!, $parentNodeId: ID!, $name: String!, $transformation: SceneNodeTransformationInput!, $visible: Boolean!) {
		updateMutation: updateSceneGroupNode(params: {id: $sceneId, name: $name, parentNodeId: $parentNodeId, transformation: $transformation, visible: $visible}) {
			... on SceneGroupNodeOutput {
				id
				originalId
				name
				cascadeModifiedAt
				modifiedAt
				defaultVersion
				lock {
					...SceneLockOutputFragment
				}
			}
			... on SceneErrorBadParentTypeOutput {
				__typename
				message
			}
			... on SceneErrorInvalidColorOutput {
				__typename
				message
			}
			... on SceneErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ErrorLockViolationOutput {
				__typename
				message
			}
		}
	}

	fragment SceneLockOutputFragment on SceneLockOutput {
		id
		name
		transactionLock
		owner {
			id
		}
	}
	)";

	const std::string kUpdateSceneLeafNodeMutation = R"(
	mutation UpdateSceneLeafNode($sceneId: ID!, $parentNodeId: ID!, $name: String!, $groupedAssetId: ID!, $transformation: SceneNodeTransformationInput = {}, $visible: Boolean = false, $visibleArtifactIds: [ID!] = []) {
		updateMutation: updateSceneLeafNode(params: {id: $sceneId, parentNodeId: $parentNodeId, groupedAssetId: $groupedAssetId, name: $name, transformation: $transformation, visible: $visible, visibleArtifactIds: $visibleArtifactIds}) {
			... on SceneLeafNodeOutput {
				id
				originalId
				name
				cascadeModifiedAt
				modifiedAt
				createdAt
				defaultVersion
				lock {
					...SceneLockOutputFragment
				}
			}
			... on SceneErrorBadParentTypeOutput {
				__typename
				message
			}
			... on SceneErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on SceneErrorGroupedAssetInDifferentProjectOutput {
				__typename
				message
			}
			... on SceneErrorArtifactNotInGroupedAssetOutput {
				__typename
				message
			}
			... on SceneErrorInvalidColorOutput {
				__typename
				message
			}
			... on ErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ErrorLockViolationOutput {
				__typename
				message
			}
		}
	}
	fragment SceneLockOutputFragment on SceneLockOutput {
		id
		name
		transactionLock
		owner {
			id
		}
	})";

	const std::string kDeleteSceneMutation = R"(
	mutation DeleteScene($sceneId: ID!) {
		deleteMutation: deleteScene(params: {sceneId: $sceneId}) {
			... on DeleteSceneOutput {
				success
			}
			... on SceneErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ErrorLockViolationOutput {
				__typename
				message
			}
		}
	}
)";

	const std::string kDeleteSceneNodeMutation = R"(
	mutation DeleteSceneNode($sceneNodeId: ID!) {
		deleteMutation: deleteSceneNode(sceneNodeId: $sceneNodeId) {
			... on DeleteSceneNodeOutput {
				success
			}
			... on SceneErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on SceneErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on ErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on ErrorLockViolationOutput {
				__typename
				message
			}
		}
	}
)";

}
#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_MUTATIONS_H__
