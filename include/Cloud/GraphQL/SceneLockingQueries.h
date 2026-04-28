//------------------------------------------------------------
// Name: SceneLockingQueries.h
//
// Description: SceneLockingQueries header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_LOCKING_QUERIES_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_LOCKING_QUERIES_H__

#include "SceneLocking.h"

namespace Hexagon::Orion::Cloud::GraphQL::Query
{

	const std::string kSceneLocksQuery = R"(
	query SceneLocks($sceneId: ID!) {
		sceneLocks(sceneId: $sceneId) {
			... on SceneLocksOutput {
				__typename
				sceneLocks {
					...SceneLockOutputFragment
				}
			}
			... on ErrorResourceAccessDeniedOutput {
				__typename
				message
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
)" + kSceneLockOutputFragment;
}

#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_LOCKING_QUERIES_H__
