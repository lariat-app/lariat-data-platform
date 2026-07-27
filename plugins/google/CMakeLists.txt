 find_package(google_cloud_cpp_storage CONFIG REQUIRED)

ldp_add_plugin(
    ldp_google_storage 
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/storage/plugin.cpp 
    LIBRARIES CURL::libcurl google-cloud-cpp::storage)