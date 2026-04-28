cmake_minimum_required (VERSION 3.24)

set(TARGET_NAME "Orion")
project("${TARGET_NAME}")
get_filename_component(PROJECT_DIR ${CMAKE_CURRENT_LIST_DIR} REALPATH)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Add the include directories of BridgeSDK
#include_directories("<BRIDGESDK_PACKAGE_PATH>/include")

get_filename_component(BRIDGE_SDK_LIBRARY_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../sdk-cloud-solutions/stable/build/conan_build/${CMAKE_BUILD_TYPE}" REALPATH CACHE)
get_filename_component(BRIDGE_SDK_INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../sdk-cloud-solutions/stable/source/include" REALPATH CACHE)

set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY "BOTH")
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE "BOTH")
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE "BOTH")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM "NEVER")
set(CMAKE_FIND_PACKAGE_PREFER_CONFIG TRUE)
set(BRIDGE_SDK_DEPENDENCIES_PATH "${BRIDGE_SDK_LIBRARY_PATH}/generators")
set(CMAKE_PREFIX_PATH "${CMAKE_PREFIX_PATH}" "${BRIDGE_SDK_DEPENDENCIES_PATH}")

if(${CMAKE_SYSTEM_NAME} STREQUAL "iOS")
	add_definitions(-DTARGET_OS_IOS=1)
endif()

function(add_target_sources TARGET GROUP_NAME)
	cmake_parse_arguments(SOURCE "" "" "FILES" ${ARGN})
	if(NOT SOURCE_FILES)
		return()
	endif()

	message("Target: ${TARGET} Group name: ${GROUP_NAME}") # Files: ${SOURCE_FILES}")
	target_sources(${TARGET} PRIVATE ${SOURCE_FILES})
	source_group("${GROUP_NAME}" FILES ${SOURCE_FILES})
endfunction()


function(add_sources_helper TARGET SOURCES_DIR SUBDIR GROUP_NAME)

	if (SUBDIR)
		set(SEARCH_PATH "${SOURCES_DIR}/${SUBDIR}/*")
		STRING(REGEX REPLACE "/" "\\\\" SOURCE_GROUP_DIR ${SUBDIR} )
		set(NEW_GROUP_NAME "${GROUP_NAME}\\${SOURCE_GROUP_DIR}")
	else()
		set(NEW_GROUP_NAME "${GROUP_NAME}")
		set(SEARCH_PATH "${SOURCES_DIR}/*")
	endif()
	file(GLOB SUBDIRECTORIES LIST_DIRECTORIES true RELATIVE "${SOURCES_DIR}" "${SEARCH_PATH}")
	file(GLOB SOURCES LIST_DIRECTORIES false "${SEARCH_PATH}")

	add_target_sources(${TARGET} ${NEW_GROUP_NAME} FILES ${SOURCES})

	foreach (SUBDIRECTORY IN LISTS SUBDIRECTORIES)
		add_sources_helper(${TARGET} "${SOURCES_DIR}" "${SUBDIRECTORY}" ${GROUP_NAME})
	endforeach()
endfunction()


#print env variables
#get_cmake_property(_variableNames VARIABLES)
#list (SORT _variableNames)
#foreach (_variableName ${_variableNames})
#    message(STATUS "${_variableName}=${${_variableName}}")
#endforeach()

find_package(Boost)
find_package(glm)
find_package(nlohmann_json)
find_package(cryptopp)

add_library(${TARGET_NAME} ${CMAKE_CURRENT_LIST_FILE})

add_sources_helper(${TARGET_NAME} "${CMAKE_CURRENT_SOURCE_DIR}/include" "" "Files")
add_sources_helper(${TARGET_NAME} "${CMAKE_CURRENT_SOURCE_DIR}/source" "" "Files")

target_include_directories(${TARGET_NAME} PRIVATE include ${BRIDGE_SDK_INCLUDE_PATH})
target_link_libraries(${TARGET_NAME} PRIVATE ${BRIDGE_SDK_LIBRARY_PATH}/libsdk_cloud_solutions.dylib Boost::headers glm::glm nlohmann_json::nlohmann_json cryptopp::cryptopp)

if (ENABLE_TESTING)
	find_package(gtest)
	set(TEST_APP_NAME "${TARGET_NAME}-test")
	set(TEST_SOURCES
		"${CMAKE_CURRENT_SOURCE_DIR}/test/main.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/TaskPoolTests.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/IAuthManager.h"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/AuthManagerFactory.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/AuthManagerFactory.h"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/MockupCloudTransactionTests.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/CustomMetadataProcessingTests.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/DummyAuth.h"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/ParsersTests.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/PersistenceTests.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/MockGraphQLManager.h"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/MockGraphQLManager.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/MockSessionManager.h"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/MockSessionManager.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/MockedModelTest.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/ModelCacheTest.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/TestConnectionParameters.h"
		"${CMAKE_CURRENT_SOURCE_DIR}/test/TestConnectionParameters.cpp"
	#	"${CMAKE_CURRENT_SOURCE_DIR}/test/ModelTest.h"
	)
	if (ENABLE_FUNCTIONAL_TESTS)
		add_compile_definitions(ENABLE_FUNCTIONAL_TESTS)
		set(FUNCTIONAL_TEST_SOURCES
			"${CMAKE_CURRENT_SOURCE_DIR}/test/CloudAuth.cpp"
			"${CMAKE_CURRENT_SOURCE_DIR}/test/CloudAuth.h"
			"${CMAKE_CURRENT_SOURCE_DIR}/test/CloudTransactionTests.cpp"
			"${CMAKE_CURRENT_SOURCE_DIR}/test/CustomMetadataTests.cpp"
			"${CMAKE_CURRENT_SOURCE_DIR}/test/ModelTest.cpp"
			"${CMAKE_CURRENT_SOURCE_DIR}/test/NodesTests.cpp"
			"${CMAKE_CURRENT_SOURCE_DIR}/test/SynchronizationFrameworkTest.h"
			"${CMAKE_CURRENT_SOURCE_DIR}/test/SynchronizationFrameworkTest.cpp"
			"${CMAKE_CURRENT_SOURCE_DIR}/test/FrameworkTests.cpp"
			"${CMAKE_CURRENT_SOURCE_DIR}/test/AnnotationTests.cpp"
		)
	endif()
	if("${CMAKE_SYSTEM_NAME}" STREQUAL "Darwin")
		add_executable(${TEST_APP_NAME} MACOSX_BUNDLE ${TEST_SOURCES} ${FUNCTIONAL_TEST_SOURCES})
		set_target_properties(${TEST_APP_NAME}
			PROPERTIES # https://cmake.org/cmake/help/latest/prop_tgt/MACOSX_BUNDLE_INFO_PLIST.html
			MACOSX_BUNDLE False
			MACOSX_BUNDLE_BUNDLE_NAME "${TEST_APP_NAME}" # CFBundleIdentifier
			MACOSX_BUNDLE_GUI_IDENTIFIER "com.hexagon"
#				MACOSX_BUNDLE_ICON_FILE "${ICON_NAME}"
#		    		MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION} # CFBundleLongVersionString, deprecated
#    				MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION} # CFBundleShortVersionString
				# and bundle resources again
#				RESOURCE "${ALL_RESOURCES}"
			RUNTIME_DIRECTORY ${BRIDGE_SDK_LIBRARY_PATH}
		)
#		set(MACOSX_BUNDLE_ICON_FILE ${ICON_NAME})
	target_include_directories(${TEST_APP_NAME} PRIVATE include ${BRIDGE_SDK_INCLUDE_PATH} ${TARGET_NAME})
	target_link_libraries(${TEST_APP_NAME} PRIVATE ${TARGET_NAME}
		${BRIDGE_SDK_LIBRARY_PATH}/libsdk_cloud_solutions.dylib
		Boost::headers
		glm::glm
		nlohmann_json::nlohmann_json
		cryptopp::cryptopp
		gtest::gtest)

	add_custom_command(TARGET ${TEST_APP_NAME} POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${TEST_APP_NAME}>/data"
		COMMAND ${CMAKE_COMMAND} -E copy_directory
			"${CMAKE_CURRENT_SOURCE_DIR}/test/data"
			"$<TARGET_FILE_DIR:${TEST_APP_NAME}>/data"
		COMMENT "Copying test/data to ${TEST_APP_NAME} output folder")
	endif()
	
endif()
