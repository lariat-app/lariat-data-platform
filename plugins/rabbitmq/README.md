# RabbitMQ Plugins

RabbitMQ plugins for Lariat Data Platform.

## Structure

This subproject has the following components:

+ `amqp` - common library for wrapping low level RabbitMQ functions 
used by plugins.
+ `rabbitmq_classic` - Plugin for `LdpMessageQueue`, based on RabbitMQ 
classic.
+ `rabbitmq_router` - Plugin for `LdpMessageRouter`, based on RabbitMQ 
topic exchange.

## Usage

For the classic and router interfaces, the configuration has a common 
`connection` parameter:

```json
"connection" : {
    "hostname": "127.0.0.1",
    "port": 5672,
    "virtual_host": "/",
    "user_env": "RABBITMQ_USER",
    "password_env": "RABBITMQ_PASS",
    "persist" : true
}
```

