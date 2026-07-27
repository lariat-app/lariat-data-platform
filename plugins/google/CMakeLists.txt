 find_package(google_cloud_cpp_storage CONFIG REQUIRED)

add_library(ldp_google_storage SHARED ${CMAKE_CURRENT_SOURCE_DIR}/storage/plugin.cpp)
target_link_libraries(ldp_google_storage PRIVATE ldpcore CURL::libcurl google-cloud-cpp::storage)
set_target_properties(ldp_google_storage PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${PLUGIN_BINARY_DIR})