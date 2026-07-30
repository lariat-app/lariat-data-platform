# Lariat Data Platform
#
# Copyright (C) 2026 Lariat.app
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

cmake_minimum_required(VERSION 3.20)

if(NOT VCPKG_ROOT)
    set(VCPKG_ROOT $ENV{VCPKG_ROOT})
    if(NOT VCPKG_ROOT)
        message(FATAL_ERROR "VCPKG_ROOT environment variable is not set. Please set it to the root of your vcpkg installation.")
    endif()
endif()

set(CMAKE_TOOLCHAIN_FILE "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")

project(lariat-data-platform)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(spdlog CONFIG REQUIRED)
find_package(yyjson CONFIG REQUIRED)

add_library(ldpcore INTERFACE)
target_include_directories(ldpcore INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_subdirectory(runtime)
add_subdirectory(example)
add_subdirectory(plugins)

file(GLOB LDPX_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
add_executable(ldpx ${LDPX_SOURCES})
target_include_directories(ldpx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(ldpx PRIVATE ldpruntime)


function(ldp_add_service TARGET_NAME)
    # Define multi-value keywords to parse lists of files and libraries
    set(oneValueArgs "")
    set(multiValueArgs SOURCES LIBRARIES)
    
    cmake_parse_arguments(ARG "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    # 1. Create the shared library target
    add_library(${TARGET_NAME} SHARED ${ARG_SOURCES})

    # 2. Link the core library to the plugin
    target_link_libraries(${TARGET_NAME} PRIVATE ldpcore)

    # 3. Link libraries (only if LIBRARIES argument was provided)
    if(ARG_LIBRARIES)
        target_link_libraries(${TARGET_NAME} PRIVATE ${ARG_LIBRARIES})
    endif()

    # 4. Apply the custom output directory
    set_target_properties(${TARGET_NAME} PROPERTIES
        PREFIX "lib"
    )
endfunction()