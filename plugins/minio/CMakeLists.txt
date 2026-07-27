find_package(miniocpp CONFIG REQUIRED)

add_library(ldp_minio SHARED ${CMAKE_CURRENT_SOURCE_DIR}/plugin.cpp)
target_link_libraries(ldp_minio PRIVATE ldpcore miniocpp::miniocpp)
set_target_properties(ldp_minio PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${PLUGIN_BINARY_DIR})