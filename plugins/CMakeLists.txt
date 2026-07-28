set(PLUGIN_BINARY_DIR ${CMAKE_CURRENT_BINARY_DIR})

function(ldp_add_plugin TARGET_NAME)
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
        PREFIX "libldp_"
        LIBRARY_OUTPUT_DIRECTORY "${PLUGIN_BINARY_DIR}"
        # On Windows, DLLs are treated as RUNTIME targets, so setting this 
        # ensures it lands in the right folder on Windows as well:
        RUNTIME_OUTPUT_DIRECTORY "${PLUGIN_BINARY_DIR}"
    )
endfunction()

add_subdirectory(google)
add_subdirectory(minio)
add_subdirectory(rabbitmq)