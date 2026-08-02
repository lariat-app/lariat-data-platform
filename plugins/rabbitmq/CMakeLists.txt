find_package(rabbitmq-c CONFIG REQUIRED)

add_library(amqp INTERFACE)
target_include_directories(amqp INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(amqp INTERFACE rabbitmq::rabbitmq-static ldpcore)

ldp_add_plugin(rabbitmq_classic
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/classic/plugin.cpp
    LIBRARIES amqp
)
ldp_add_plugin(rabbitmq_router
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/router/plugin.cpp
    LIBRARIES amqp
)