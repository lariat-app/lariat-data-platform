find_package(miniocpp CONFIG REQUIRED)

ldp_add_plugin(
    minio 
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/plugin.cpp 
    LIBRARIES miniocpp::miniocpp)