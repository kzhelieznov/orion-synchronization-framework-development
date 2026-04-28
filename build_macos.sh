#!/bin/bash

# ------------- DEBUG -----------------
BUILD_TYPE="Debug"
conan install . --generator xcode --build missing -if build/. -c tools.cmake.cmaketoolchain:generator=Xcode\
 -s build_type=$BUILD_TYPE -s arch=armv8 -s compiler="clang" -s compiler.version=16 \
 -s compiler.libcxx="libc++" -s compiler.cppstd="20" -o enable_testing=True -o enable_functional_tests=True
conan build . -if build/.

# ----------- RELEASE
#BUILD_TYPE="Release"
#conan install stable/source/. --build missing -if stable/build/conan_build/. -s build_type=$BUILD_TYPE -s arch=$ARCH -s compiler="$COMPILER" -s compiler.version=$VERSION -s compiler.libcxx="libc++" -s compiler.cppstd="20";
#
#	conan build stable/source/. -if stable/build/conan_build/.


