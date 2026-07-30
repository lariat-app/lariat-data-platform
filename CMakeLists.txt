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