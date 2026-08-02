/*
 * Copyright (c) 2026 Maxtek Consulting, LLC
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef AMQP_HPP
#define AMQP_HPP

#include <ldp_plugin.hpp>

#include <rabbitmq-c/amqp.h>
#include <rabbitmq-c/tcp_socket.h>

#include <algorithm>
#include <array>
#include <memory>
#include <mutex>
#include <optional>

#include <cstdlib>

namespace amqp
{
    class Connection
    {
    private:
        std::array<bool, AMQP_DEFAULT_MAX_CHANNELS> _channelInUse{};
        std::unique_ptr<amqp_connection_state_t_, decltype(&amqp_destroy_connection)> _connection{amqp_new_connection(), &amqp_destroy_connection};
        amqp_socket_t *_socket;
        amqp_basic_properties_t _basicProperties;
        std::mutex _rpcMutex;

        std::string getEnv(const std::optional<std::string> &key, const std::string &defaultValue) const
        {
            std::string result(defaultValue);
            if (key.has_value())
            {
                LDP_TRACE("amqp::Connection: looking up environment variable %s", key->c_str());
                const char *value = std::getenv(key->c_str());
                if (value)
                {
                    result = std::string(value);
                    LDP_TRACE("amqp::Connection: parsed environment variable of length %zu", result.size());
                }
                else
                {
                    LDP_WARNING("amqp::Connection: environment variable %s not set, using default value: %s", key->c_str(), defaultValue.c_str());
                }
            }
            else
            {
                LDP_TRACE("amqp::Connection: no environment variable specified, using default value: %s", defaultValue.c_str());
            }
            return result;
        }

    public:
        Connection() = default;
        ~Connection() = default;
        bool configure(const LdpConfig::ObjectReader &reader, bool durable)
        {
            bool result(false);
            _socket = amqp_tcp_socket_new(_connection.get());
            if (_socket)
            {
                std::string hostname = reader.getString("hostname").value_or("localhost");
                int port = reader.getInt("port").value_or(5672);
                int rc = amqp_socket_open(_socket, hostname.c_str(), port);
                if (rc == AMQP_STATUS_OK)
                {
                    std::string username = getEnv(reader.getString("user_env"), "guest");
                    std::string password = getEnv(reader.getString("password_env"), "guest");
                    std::string vhost = reader.getString("virtual_host").value_or(AMQP_DEFAULT_VHOST);
                    amqp_rpc_reply_t reply = amqp_login(
                        _connection.get(),
                        vhost.c_str(),
                        AMQP_DEFAULT_MAX_CHANNELS,
                        AMQP_DEFAULT_FRAME_SIZE,
                        AMQP_DEFAULT_HEARTBEAT,
                        AMQP_SASL_METHOD_PLAIN,
                        username.c_str(),
                        password.c_str());
                    rc = reply.reply_type;
                    if (rc == AMQP_RESPONSE_NORMAL)
                    {
                        const uint8_t deliveryMode = durable ? AMQP_DELIVERY_PERSISTENT : AMQP_DELIVERY_NONPERSISTENT;
                        _basicProperties = amqp_basic_properties_t{
                            ._flags = AMQP_BASIC_DELIVERY_MODE_FLAG,
                            .delivery_mode = deliveryMode};
                        result = true;
                    }
                    else
                    {
                        LDP_ERROR("amqp::Connection: failed to login to AMQP broker: %s", amqp_error_string2(rc));
                    }
                }
                else
                {
                    LDP_ERROR("amqp::Connection: failed to open AMQP socket: %s", amqp_error_string2(rc));
                }
            }
            else
            {
                LDP_ERROR("amqp::Connection: failed to create AMQP socket");
            }
            return result;
        }
        bool acquireChannel(amqp_channel_t &channel)
        {
            bool result(false);
            auto it = std::find(_channelInUse.begin(), _channelInUse.end(), false);
            if (it != _channelInUse.end())
            {
                const size_t index = std::distance(_channelInUse.begin(), it);
                amqp_channel_t newChannel = static_cast<amqp_channel_t>(index + 1);
                *it = true;
                if (rpc("amqp_channel_open", (amqp_channel_open_ok_t **)nullptr, amqp_channel_open, _connection.get(), newChannel))
                {
                    channel = newChannel;
                    result = true;
                }
                else
                {
                    LDP_ERROR("amqp::Connection: failed to open channel %u", newChannel);
                    *it = false;
                }
            }
            else
            {
                LDP_ERROR("amqp::Connection: no available channels");
            }
            return result;
        }

        void releaseChannel(amqp_channel_t channel)
        {
            if (channel > 0 && channel <= AMQP_DEFAULT_MAX_CHANNELS)
            {
                size_t index = static_cast<size_t>(channel - 1);
                if (_channelInUse[index])
                {
                    const amqp_rpc_reply_t reply = amqp_channel_close(_connection.get(), channel, AMQP_REPLY_SUCCESS);
                    if (reply.reply_type == AMQP_RESPONSE_NORMAL)
                    {
                        _channelInUse[index] = false;
                    }
                    else
                    {
                        LDP_ERROR("amqp::Connection: failed to close channel %u: %s", channel, amqp_error_string2(reply.library_error));
                    }
                }
                else
                {
                    LDP_WARNING("amqp::Connection: channel %u is not in use", channel);
                }
            }
            else
            {
                LDP_WARNING("amqp::Connection: invalid channel number %u", channel);
            }
        }

        amqp_connection_state_t getState() const
        {
            return _connection.get();
        }

        const amqp_basic_properties_t *getBasicProperties() const
        {
            const amqp_basic_properties_t *constProperties = &_basicProperties;
            return constProperties;
        }

        template <typename F, typename Result, typename... Args>
        bool rpc(const char *name, Result *result, F &&func, amqp_connection_state_t conn, Args &&...args)
        {
            std::unique_lock<std::mutex> lock(_rpcMutex);
            bool ok(false);
            if (result)
            {
                *result = func(conn, args...);
            }
            else
            {
                func(conn, args...);
            }

            const amqp_rpc_reply_t reply = amqp_get_rpc_reply(conn);
            if (reply.reply_type == AMQP_RESPONSE_NORMAL)
            {
                ok = true;
            }
            else
            {
                LDP_ERROR("amqp::Connection: RPC %s failed: %s", name, amqp_error_string2(reply.library_error));
            }
            return ok;
        }
    };

    class Client
    {
    private:
        Connection &_connection;
        amqp_channel_t _channel;

    public:
        Client(Connection &connection, amqp_channel_t channel);
        ~Client();
        Connection &getConnection()
        {
            return _connection;
        }

        amqp_channel_t getChannel() const
        {
            return _channel;
        }

        const amqp_basic_properties_t *getProperties() const
        {
            return _connection.getBasicProperties();
        }
    };

    class Delivery : public LdpMessageDelivery
    {
    private:
        amqp_connection_state_t _connection;
        amqp_channel_t _channel;
        uint64_t _deliveryTag;

    public:
        Delivery(amqp_connection_state_t connection, amqp_channel_t channel, uint64_t deliveryTag)
            : _connection(connection), _channel(channel), _deliveryTag(deliveryTag) {}

        void acknowledge() override
        {
            const int rc = amqp_basic_ack(_connection, _channel, _deliveryTag, 0);
            if (rc < AMQP_STATUS_OK)
            {
                LDP_ERROR("amqp_basic_ack: %s", amqp_error_string2(rc));
            }
        }

        void reject(bool requeue) override
        {
            const int rc = amqp_basic_reject(_connection, _channel, _deliveryTag, requeue ? 1 : 0);
            if (rc < AMQP_STATUS_OK)
            {
                LDP_ERROR("amqp_basic_reject: %s", amqp_error_string2(rc));
            }
        }
    };

    class ElementBase
    {
    private:
        bool declareQueue(std::string &queueName, bool durable, bool exclusive, bool autoDelete)
        {
            amqp_bytes_t queueNameBytes = amqp_empty_bytes;
            if (!queueName.empty())
            {
                queueNameBytes = amqp_cstring_bytes(queueName.c_str());
            }
            amqp_queue_declare_ok_t *queueDeclareResult = nullptr;
            const bool result = _client->getConnection().rpc("amqp_queue_declare", &queueDeclareResult, amqp_queue_declare,
                                                             _client->getConnection().getState(),
                                                             _client->getChannel(),
                                                             queueNameBytes,
                                                             0,
                                                             durable ? 1 : 0,
                                                             exclusive ? 1 : 0,
                                                             autoDelete ? 1 : 0,
                                                             amqp_empty_table);
            if (result)
            {
                if (queueName.empty())
                {
                    queueName = std::string(static_cast<const char *>(queueDeclareResult->queue.bytes), queueDeclareResult->queue.len);
                    LDP_TRACE("amqp::ElementBase: declared queue with generated name: %s", queueName.c_str());
                }
            }
            else
            {
                LDP_ERROR("amqp_queue_declare: failed to declare queue: %s", queueName.c_str());
            }
            return result;
        }

    protected:
        std::unique_ptr<Client> _client;
        const std::string _defaultExchangeName = "";

    public:
        ElementBase(Client *client) : _client(client)
        {
        }

        virtual ~ElementBase() = default;

        bool basicPublish(const std::string &exchange, const std::string &routingKey, const uint8_t *data, size_t size)
        {
            amqp_bytes_t body = {
                .len = size,
                .bytes = const_cast<uint8_t *>(data)};

            const int rc = amqp_basic_publish(
                _client->getConnection().getState(),
                _client->getChannel(),
                amqp_cstring_bytes(exchange.c_str()),
                amqp_cstring_bytes(routingKey.c_str()),
                0,
                0,
                _client->getProperties(),
                body);
            if (rc < AMQP_STATUS_OK)
            {
                LDP_ERROR("amqp_basic_publish: %s", amqp_error_string2(rc));
            }
            return rc == AMQP_STATUS_OK;
        }

        bool basicConsume(const std::string &queueName, bool exclusive)
        {
            return _client->getConnection().rpc("amqp_basic_consume", (amqp_basic_consume_ok_t **)nullptr, amqp_basic_consume,
                                                _client->getConnection().getState(),
                                                _client->getChannel(),
                                                amqp_cstring_bytes(queueName.c_str()),
                                                amqp_empty_bytes,
                                                0,
                                                1,
                                                exclusive ? 1 : 0,
                                                amqp_empty_table);
            ;
        }

        bool read(std::optional<amqp_envelope_t> &envelope, std::chrono::milliseconds timeout)
        {
            const timeval timeoutVal = {
                .tv_sec = static_cast<time_t>(timeout.count() / 1000),
                .tv_usec = static_cast<suseconds_t>((timeout.count() % 1000) * 1000)};
            bool result(false);
            amqp_envelope_t env;
            amqp_maybe_release_buffers(_client->getConnection().getState());
            const amqp_rpc_reply_t reply = amqp_consume_message(_client->getConnection().getState(), &env, &timeoutVal, 0);
            if (reply.reply_type == AMQP_RESPONSE_NORMAL)
            {
                envelope = env;
                result = true;
            }
            else if (reply.reply_type == AMQP_RESPONSE_LIBRARY_EXCEPTION && reply.library_error == AMQP_STATUS_TIMEOUT)
            {
                envelope = std::nullopt;
                result = true;
            }
            else
            {
                LDP_ERROR("amqp_consume_message: %s", amqp_error_string2(reply.library_error));
            }
            return result;
        }

        bool declareExchange(const std::string &exchangeName)
        {
            return _client->getConnection().rpc("amqp_exchange_declare", (amqp_exchange_declare_ok_t **)nullptr, amqp_exchange_declare,
                                                _client->getConnection().getState(),
                                                _client->getChannel(),
                                                amqp_cstring_bytes(exchangeName.c_str()),
                                                amqp_cstring_bytes("topic"),
                                                0,
                                                0,
                                                0,
                                                0,
                                                amqp_empty_table);
        }

        bool findQueue(const std::string &queueName)
        {
            std::string queueNameCopy(queueName);
            return declareQueue(queueNameCopy, true, false, false);
        }

        bool createQueue(std::string &queueName)
        {
            return declareQueue(queueName, false, true, true);
        }

        bool bindQueue(const std::string &queueName, const std::string &exchangeName, const std::string &routingKeyPattern)
        {
            return _client->getConnection().rpc("amqp_queue_bind", (amqp_queue_bind_ok_t **)nullptr, amqp_queue_bind,
                                                _client->getConnection().getState(),
                                                _client->getChannel(),
                                                amqp_cstring_bytes(queueName.c_str()),
                                                amqp_cstring_bytes(exchangeName.c_str()),
                                                amqp_cstring_bytes(routingKeyPattern.c_str()),
                                                amqp_empty_table);
        }

        bool unbindQueue(const std::string &queueName, const std::string &exchangeName, const std::string &routingKeyPattern)
        {
            return _client->getConnection().rpc("amqp_queue_unbind", (amqp_queue_unbind_ok_t **)nullptr, amqp_queue_unbind,
                                                _client->getConnection().getState(),
                                                _client->getChannel(),
                                                amqp_cstring_bytes(queueName.c_str()),
                                                amqp_cstring_bytes(exchangeName.c_str()),
                                                amqp_cstring_bytes(routingKeyPattern.c_str()),
                                                amqp_empty_table);
        }
    };

    class PluginBase
    {
    protected:
        Connection _connection;

    protected:
        PluginBase() = default;
        virtual ~PluginBase() = default;
        bool configureConnection(const LdpConfig::Object &connectionConfig, bool durable)
        {
            LdpConfig::ObjectReader reader(connectionConfig);
            return _connection.configure(reader, durable);
        }
        Client *createClient()
        {
            std::unique_ptr<Client> result(nullptr);
            amqp_channel_t channel;
            if (_connection.acquireChannel(channel))
            {
                result = std::make_unique<Client>(_connection, channel);
            }
            else
            {
                LDP_ERROR("amqp::PluginBase: failed to acquire channel for client");
            }
            return result.release();
        }
    };
}

#endif