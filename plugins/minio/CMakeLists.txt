find_package(miniocpp CONFIG REQUIRED)

ldp_add_plugin(
    ldp_minio 
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/plugin.cpp 
    LIBRARIES miniocpp::miniocpp)