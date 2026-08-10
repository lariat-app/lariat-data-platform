find_package(Libevent CONFIG REQUIRED)

# This would typically be done using ldp_add_service
add_library(example_service SHARED ${CMAKE_CURRENT_SOURCE_DIR}/service.cpp)
target_link_libraries(example_service PRIVATE ldpcore libevent::core libevent::extra yyjson::yyjson spdlog::spdlog)
set_target_properties(example_service PROPERTIES
    PREFIX "lib"
)

# This would typically be done using ldp_add_plugin
add_library(example_message_queue SHARED ${CMAKE_CURRENT_SOURCE_DIR}/plugin.cpp)
target_link_libraries(example_message_queue PRIVATE ldpcore)
set_target_properties(example_message_queue PROPERTIES
    PREFIX "libldp_"
)