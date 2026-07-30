file(GLOB LDP_RUNTIME_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

add_library(ldpruntime STATIC ${LDP_RUNTIME_SOURCES})
target_include_directories(ldpruntime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ldpruntime PUBLIC ldpcore spdlog::spdlog yyjson::yyjson)