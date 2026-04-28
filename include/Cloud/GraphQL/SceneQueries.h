//------------------------------------------------------------
// Name: SceneQueries.h
//
// Description: SceneQueries header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_QUERIES_H__
#define __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_QUERIES_H__

#include "AnnotationFragments.h"

namespace Hexagon::Orion::Cloud::GraphQL::Query
{
	const std::string kGetAllScenes = R"(
	query GetSceneDetails($sceneId: ID!) {
		scene(params: {sceneId: $sceneId}) {
			... on SceneOutput {
				id
				name
				modifiedAt
				createdAt
				modifiedBy {
					id
				}
				createdBy {
					id
				}
				rootNode {
					childNodes {
						...OnLeafNode
						...OnSetupOrBundleNode
					}
					annotations {
						...AnnotationFragment
						...OnAnnotationErrorOperationNotAllowed
						...OnAnnotationErrorAccessDenied
					}
					originalId
					defaultVersion
					lock {
						...SceneLockOutputFragment
					}
				}
				project {
					id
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
		}
	}

	fragment OnSetupOrBundleNode on SceneGroupNodeOutput {
		id
		name
		childNodes {
			...OnSetupNode
			...OnLeafNode
		}
		annotations {
			...AnnotationFragment
			...OnAnnotationErrorOperationNotAllowed
			...OnAnnotationErrorAccessDenied
		}
		visible
		transformation {
			position {
				x
				y
				z
			}
			rotation {
				x
				y
				z
			}
			scale {
				x
				y
				z
			}
		}
		modifiedBy {
			id
		}
		modifiedAt
		cascadeModifiedAt
		locked
		createdAt
		createdBy {
			id
		}
		defaultVersion
		originalId
		lock {
			...SceneLockOutputFragment
		}
	}

	fragment OnSetupNode on SceneGroupNodeOutput {
		id
		name
		childNodes {
			...OnLeafNode
		}
		annotations {
			...AnnotationFragment
			...OnAnnotationErrorOperationNotAllowed
			...OnAnnotationErrorAccessDenied
		}
		transformation {
			position {
				x
				y
				z
			}
			rotation {
				x
				y
				z
			}
			scale {
				x
				y
				z
			}
		}
		visible
		scene {
			id
		}
		modifiedAt
		cascadeModifiedAt
		locked
		createdAt
		originalId
		lock {
			...SceneLockOutputFragment
		}
		defaultVersion
	}

	fragment OnLeafNode on SceneLeafNodeOutput {
		id
		name
		annotations {
			...AnnotationFragment
			...OnAnnotationErrorOperationNotAllowed
			...OnAnnotationErrorAccessDenied
		}
		transformation {
			position {
				x
				y
				z
			}
			rotation {
				x
				y
				z
			}
			scale {
				x
				y
				z
			}
		}
		visible
		createdAt
		modifiedAt
		cascadeModifiedAt
		scene {
			id
		}
		originalId
		lock {
			...SceneLockOutputFragment
		}
		defaultVersion
	}

	fragment OnAnnotationErrorOperationNotAllowed on AnnotationErrorOperationNotAllowedOutput {
		__typename
		message
	}

	fragment OnAnnotationErrorAccessDenied on AnnotationErrorAccessDeniedOutput {
		__typename
		message
	}

	fragment SceneLockOutputFragment on SceneLockOutput {
		id
		name
		transactionLock
 		owner {
 			id
 		}
	}
	)"
	+ kAnnotationFragment;

	const std::string kGetProjectScenesQuery = R"(
	query GetScenesForProject($projectId: ID!) {
		project(projectId: $projectId) {
			... on ProjectOutput {
			name
			id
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
		scenes(params: {projectId: $projectId}) {
			... on ScenesOutput {
				__typename
				contents {
					id
					name
					modifiedAt
					type
					rootNode {
						id
						originalId
						defaultVersion
						lock {
							...SceneLockOutputFragment
						}
						childNodes {
							... on SceneGroupNodeOutput {
								id
								name
								modifiedAt
								cascadeModifiedAt
								originalId
								defaultVersion
								lock {
									...SceneLockOutputFragment
								}
								childNodes {
									... on SceneLeafNodeOutput {
										id
										name
										modifiedAt
										cascadeModifiedAt
										originalId
										defaultVersion
										lock {
											...SceneLockOutputFragment
										}
									}
									... on SceneGroupNodeOutput {
										id
										name
										modifiedAt
										cascadeModifiedAt
										originalId
										defaultVersion
										lock {
											...SceneLockOutputFragment
										}
										childNodes {
											... on SceneLeafNodeOutput {
												id
												name
												modifiedAt
												cascadeModifiedAt
												originalId
												defaultVersion
												lock {
													...SceneLockOutputFragment
												}
											}
										}
									}
								}
								originalId
								defaultVersion
								lock {
									...SceneLockOutputFragment
								}
							}
							... on SceneLeafNodeOutput {
								id
								name
								modifiedAt
								cascadeModifiedAt
								originalId
								defaultVersion
								lock {
									...SceneLockOutputFragment
								}
							}
						}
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
		transactionLock
		name
		owner {
 			id
		}
	}
	)";

	const std::string kGetProjectFromSceneQuery = R"(
	query GetProjectFromScene($sceneId: ID = "") {
		scene(params: {sceneId: $sceneId}) {
			... on SceneOutput {
				id
				project {
					id
					rootFolder {
						id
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
		}
	}
	)";


	const std::string kGetSceneDetailsQuery = R"(
	query GetSceneDetails($sceneId: ID = "") {
		scene(params: {sceneId: $sceneId}) {
			... on SceneOutput {
				id
				name
				createdAt
				createdBy {
					id
				}
				modifiedAt
				modifiedBy {
					id
				}
				thumbnail {
					id
					thumbnailLocation
					thumbnailSignatureValidUntil
				}
				type
				project {
					id
					name
					rootFolder {
						id
					}
				}
				rootNode {
					annotations {
						...OnAnnotationOutputFragment
						... on AnnotationErrorOperationNotAllowedOutput {
							__typename
							message
						}
						... on AnnotationErrorAccessDeniedOutput {
							__typename
							message
						}
					}
					id
					originalId
					defaultVersion
					modifiedAt
					cascadeModifiedAt
					lock {
						...SceneLockOutputFragment
					}
					childNodes {
						... on SceneLeafNodeOutput {
							__typename
							id
							originalId
							defaultVersion
						}
						... on SceneGroupNodeOutput {
							__typename
							id
							originalId
							defaultVersion
							childNodes {
								... on SceneLeafNodeOutput {
									__typename
									id
									originalId
									defaultVersion
								}
								... on SceneGroupNodeOutput {
									__typename
									id
									originalId
									defaultVersion
									childNodes {
										... on SceneLeafNodeOutput {
											__typename
											id
											originalId
											defaultVersion
										}
										... on SceneGroupNodeOutput {
											__typename
											id
											originalId
											defaultVersion
										}
									}
								}
							}
						}
					}
					version
					defaultVersion
				}
				customDocuments(pagination: {pageNumber: 0, pageSize: 32}) {
					contents {
						...CustomDocumentOutputFragment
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
		}
	}
	fragment OnAnnotationOutputFragment on AnnotationsOutput {
		__typename
		labelAnnotations {
			id
		}
		limitingBoxAnnotations {
			id
		}
		measurementAnnotations {
			id
		}
	}

	fragment CustomDocumentOutputFragment on CustomDocumentOutput {
		createdAt
		document
		id
		originalId
		parentId
		parentType
		version
	}

	fragment SceneLockOutputFragment on SceneLockOutput {
		id
		transactionLock
		name
		owner {
 			id
 		}
	}
	)";

	const std::string kGetSceneNodeDetailsQuery = R"(
	query GetSceneNodeDetails($nodeId: ID!) {
		sceneNode(params: {nodeId: $nodeId}) {
			...OnSceneLeafNodeOutputFragment
			...OnSceneGroupNodeOutputFragment
			...OnSceneRootNodeOutputFragment
		}
	}

	fragment OnSceneLeafNodeOutputFragment on SceneLeafNodeOutput {
		__typename
		id
		originalId
		defaultVersion
		lock {
			...SceneLockOutputFragment
		}
		name
		annotations {
			...AnnotationFragment
			... on AnnotationErrorOperationNotAllowedOutput {
				__typename
				message
			}
			... on AnnotationErrorAccessDeniedOutput {
				__typename
				message
			}
		}
		assetReference {
			id
			groupedAsset {
				asset {
					id
					groupedAssetId
				}
				id
			}
			modifiedAt
		}
		createdAt
		createdBy {
			id
		}
		locked
		modifiedAt
		cascadeModifiedAt
		modifiedBy {
			id
		}
		parentNode {
			... on SceneGroupNodeOutput {
				__typename
				id
				originalId
				defaultVersion
				lock {
					...SceneLockOutputFragment
				}
				scene {
					id
				}
			}
			... on SceneRootNodeOutput {
				__typename
				id
				originalId
				defaultVersion
				lock {
					...SceneLockOutputFragment
				}
				scene {
					id
				}
			}
		}
		scene {
			id
		}
		visible
		transformation {
			...SceneNodeTransformationOutputFragment
		}
		customDocuments(pagination: {pageNumber: 0, pageSize: 32}) {
			contents {
				...CustomDocumentOutputFragment
			}
		}
	}

	fragment OnSceneGroupNodeOutputFragment on SceneGroupNodeOutput {
		__typename
		id
		originalId
		defaultVersion
		lock {
			...SceneLockOutputFragment
		}
		name
		annotations {
			...AnnotationFragment
			... on AnnotationErrorOperationNotAllowedOutput {
				message
			}
			... on AnnotationErrorAccessDeniedOutput {
				message
			}
		}
		childNodes {
			...CommonLeafNodeOutputFragment
			...SingleChildGroupNodeOutputFragment
		}
		createdAt
		createdBy {
			id
		}
		modifiedAt
		cascadeModifiedAt
		modifiedBy {
			id
		}
		parentNode {
			... on SceneGroupNodeOutput {
				__typename
				id
				originalId
				defaultVersion
				lock {
					...SceneLockOutputFragment
				}
				scene {
					id
				}
			}
			... on SceneRootNodeOutput {
				__typename
				id
				originalId
				defaultVersion
				lock {
					...SceneLockOutputFragment
				}
				scene {
					id
				}
			}
		}
		scene {
			id
		}
		transformation {
			...SceneNodeTransformationOutputFragment
		}
		visible
		customDocuments(pagination: {pageNumber: 0, pageSize: 32}) {
			contents {
				...CustomDocumentOutputFragment
			}
		}
	}

	fragment OnSceneRootNodeOutputFragment on SceneRootNodeOutput {
		__typename
		id
		originalId
		defaultVersion
		lock {
			...SceneLockOutputFragment
		}
		version
		scene {
			id
			name
			modifiedAt
		}
		annotations {
			...AnnotationFragment
			... on AnnotationErrorOperationNotAllowedOutput {
				message
			}
			... on AnnotationErrorAccessDeniedOutput {
				message
			}
		}
		childNodes {
			...CommonLeafNodeOutputFragment
			...CommonGroupNodeOutputFragment
		}
	}

	fragment SceneNodeTransformationOutputFragment on SceneNodeTransformationOutput {
		position {
			x
			y
			z
		}
		rotation {
			x
			y
			z
		}
		scale {
			x
			y
			z
		}
	}
	fragment CustomDocumentOutputFragment on CustomDocumentOutput {
		createdAt
		document
		id
		parentId
		parentType
		version
	}

	fragment SceneLockOutputFragment on SceneLockOutput {
		id
		name
		transactionLock
		owner {
 			id
 		}
	}

	fragment SingleChildGroupNodeOutputFragment on SceneGroupNodeOutput {
		__typename
		id
		originalId
		defaultVersion
		lock {
			...SceneLockOutputFragment
		}
		childNodes {
			...CommonLeafNodeOutputFragment
			... on SceneGroupNodeOutput {
				__typename
				id
				originalId
				defaultVersion
				lock {
					...SceneLockOutputFragment
				}
			}
		}
	}

	fragment CommonGroupNodeOutputFragment on SceneGroupNodeOutput {
		__typename
		id
		originalId
		defaultVersion
		lock {
			...SceneLockOutputFragment
		}
		childNodes {
			...CommonLeafNodeOutputFragment
			...SingleChildGroupNodeOutputFragment
		}
	}

	fragment CommonLeafNodeOutputFragment on SceneLeafNodeOutput {
		__typename
		id
		originalId
		defaultVersion
		lock {
			...SceneLockOutputFragment
		}
	}
	)"
	+ kAnnotationFragment;
}
#endif // __HEXAGON_ORION_CLOUD_GRAPHQL_SCENE_QUERIES_H__
