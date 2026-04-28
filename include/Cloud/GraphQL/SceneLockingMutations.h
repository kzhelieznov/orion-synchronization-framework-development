//------------------------------------------------------------
// Name: SceneLockingMutations.h
//
// Description: SceneLockingMutations header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_LOCKING_MUTATIONS_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_LOCKING_MUTATIONS_H__

#include "SceneLocking.h"

namespace Hexagon::Orion::Cloud::GraphQL::Mutation
{
	const std::string kStartTransactionMutation = R"(
	mutation StartTransaction($name: String!, $sceneNodeIds: [ID!]!) {
		createLock: startSceneTransaction(params: {sceneNodeIds: $sceneNodeIds, name: $name}) {
			...SceneLockOutputFragment
			... on ErrorInputValidationFailedOutput {
				__typename
				message
			}
			... on ErrorResourceNotFoundOutput {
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
		}
	}
	)" + kSceneLockOutputFragment;

	const std::string kEndTransactionMutation = R"(
	mutation EndTransaction($commit: Boolean!, $sceneLockId: ID!) {
		releaseLock: endSceneTransaction(params: {sceneLockId: $sceneLockId, commit: $commit}) {
			... on DeleteOperationOutput {
				id
			}
			... on ErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ErrorResourceNotFoundOutput {
				__typename
				message
			}
			... on ErrorInputValidationFailedOutput {
				__typename
				message
			}
		}
	})";

	const std::string kAddToSceneLockMutation = R"(
	mutation AddToSceneLock($sceneLockId: ID!, $sceneNodeIds: [ID!]!) {
		createLock: addToSceneLock(params: {sceneLockId: $sceneLockId, sceneNodeIds: $sceneNodeIds}) {
			...SceneLockOutputFragment
			... on SceneErrorInvalidLockDefinitionOutput {
				__typename
				message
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
	)" + kSceneLockOutputFragment;

	const std::string kCreateSceneLockMutation = R"(
	mutation CreateSceneLock($name: String!, $sceneNodeIds: [ID!]!) {
		createLock: createSceneLock(
				params: {sceneNodeIds: $sceneNodeIds, name: $name, operationScopes: ALL, ownerRestriction: FULL}
				) {
					...SceneLockOutputFragment
					... on ErrorResourceNotFoundOutput {
						__typename
						message
					}
					... on ErrorResourceAccessDeniedOutput {
						__typename
						message
					}
					... on SceneErrorInvalidLockDefinitionOutput {
						__typename
						message
					}
				}
	}
	)" + kSceneLockOutputFragment;

	const std::string kReleaseSceneLockMutation = R"(
	mutation ReleaseSceneLock($sceneLockId: ID!) {
		releaseLock: releaseSceneLock(sceneLockId: $sceneLockId) {
			... on DeleteOperationOutput {
				id
			}
			... on ErrorResourceAccessDeniedOutput {
				__typename
				message
			}
			... on ErrorResourceNotFoundOutput {
				__typename
				message
			}
			... on ErrorInputValidationFailedOutput {
				__typename
				message
			}
		}
	})";
}
#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_LOCKING_MUTATIONS_H__
