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

#include <amqp.hpp>

#include <atomic>
#include <regex>
#include <thread>

static std::regex topicPatternToRegex(const std::string &pattern)
{
    std::string regexPattern;
    for (char c : pattern)
    {
        switch (c)
        {
        case '.':
            regexPattern += "\\.";
            break;
        case '*':
            regexPattern += "[^.]+";
            break;
        case '#':
            regexPattern += ".*";
            break;
        default:
            regexPattern += c;
            break;
        }
    }
    return std::regex(regexPattern);
}

class RabbitMQRouterDemux
{
private:
    struct Subscription
    {
        std::string topicPattern;
        std::regex regexPattern;
        LdpMessageRouterSource::Callback callback;
    };
    amqp::Connection &_connection;
    std::map<amqp_channel_t, std::vector<Subscription>> _subscriptions;
    bool _running = false;
    std::thread _consumerThread;
    void consumeMessage(const amqp_envelope_t &envelope)
    {
        amqp_channel_t channel = envelope.channel;
        auto it = _subscriptions.find(channel);
        if (it != _subscriptions.end())
        {
            const std::string topic(static_cast<const char *>(envelope.routing_key.bytes), envelope.routing_key.len);
            const uint8_t *data = static_cast<const uint8_t *>(envelope.message.body.bytes);
            size_t size = envelope.message.body.len;
            amqp::Delivery delivery(_connection.getState(), channel, envelope.delivery_tag);
            for (const Subscription &subscription : it->second)
            {
                if (std::regex_match(topic, subscription.regexPattern))
                {
                    subscription.callback(topic, data, size, delivery);
                }
            }
        }
        else
        {
            LDP_WARNING("RabbitMQRouterDemux: received message on unmapped channel: %d", channel);
        }
    }

    void consumerLoop()
    {
        const timeval timeout = {0, 50000};
        amqp_connection_state_t connection = _connection.getState();
        LDP_DEBUG("RabbitMQRouterDemux: starting consumer loop on thread: %d", std::this_thread::get_id());
        while (_running)
        {
            if (!_subscriptions.empty())
            {
                amqp_maybe_release_buffers(connection);
                amqp_envelope_t envelope;
                const amqp_rpc_reply_t reply = amqp_consume_message(connection, &envelope, &timeout, 0);
                if (reply.reply_type == AMQP_RESPONSE_NORMAL)
                {
                    consumeMessage(envelope);
                }
                else
                {
                    if (reply.reply_type == AMQP_RESPONSE_LIBRARY_EXCEPTION && reply.library_error != AMQP_STATUS_TIMEOUT)
                    {
                        LDP_ERROR("RabbitMQRouterDemux: failed to consume message: %s", amqp_error_string2(reply.library_error));
                    }
                }
            }
            else
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
        }
        LDP_DEBUG("RabbitMQRouterDemux: exiting consumer loop on thread: %d", std::this_thread::get_id());
    }

public:
    RabbitMQRouterDemux(amqp::Connection &connection) : _connection(connection)
    {
        _running = true;
        _consumerThread = std::thread(&RabbitMQRouterDemux::consumerLoop, this);
    }
    
    bool mapChannel(amqp_channel_t channel)
    {
        bool result(false);
        if (_subscriptions.find(channel) == _subscriptions.end())
        {
            _subscriptions[channel] = std::vector<Subscription>();
            result = true;
        }
        else
        {
            LDP_ERROR("RabbitMQRouterDemux: channel %d is already mapped", channel);
        }
        return result;
    }
    
    void unmapChannel(amqp_channel_t channel)
    {
        auto it = _subscriptions.find(channel);
        if (it != _subscriptions.end())
        {
            _subscriptions.erase(it);
        }
        else
        {
            LDP_WARNING("RabbitMQRouterDemux: channel %d is not mapped", channel);
        }
    }

    bool addSubscription(amqp_channel_t channel, const std::string &topicPattern, const LdpMessageRouterSource::Callback &callback)
    {
        bool result(false);
        auto it = _subscriptions.find(channel);
        if (it != _subscriptions.end())
        {
            Subscription subscription = {
                .topicPattern = topicPattern,
                .regexPattern = topicPatternToRegex(topicPattern),
                .callback = callback
            };
            it->second.push_back(subscription);
            result = true;
        }
        else
        {
            LDP_ERROR("RabbitMQRouterDemux: channel %d is not mapped", channel);
        }
        return result;
    }

    bool removeSubscription(amqp_channel_t channel, const std::string &topicPattern)
    {
        bool result(false);
        auto it = _subscriptions.find(channel);
        if (it != _subscriptions.end())
        {
            auto &subscriptions = it->second;
            subscriptions.erase(
                std::remove_if(subscriptions.begin(), subscriptions.end(),
                               [&](const Subscription &subscription) {
                                   return subscription.topicPattern == topicPattern;
                               }),
                subscriptions.end());
            result = true;
        }
        else
        {
            LDP_WARNING("RabbitMQRouterDemux: channel %d is not mapped", channel);
        }
        return result;
    }
};

class RabbitMQRouterSource : public LdpMessageRouterSource, public amqp::ElementBase
{
private:
    const std::string &_exchangeName;
    std::string _queueName;
    RabbitMQRouterDemux *_demux;
    amqp_channel_t _channel;
public:
    RabbitMQRouterSource(amqp::Client *client, std::string &exchangeName)
        : amqp::ElementBase(client), _exchangeName(exchangeName), _demux(nullptr), _channel(client->getChannel())
    {
    }

    ~RabbitMQRouterSource()
    {
        if (_demux)
        {
            _demux->unmapChannel(_channel);
        }
    }

    bool initialize(RabbitMQRouterDemux *demux)
    {
        bool result = createQueue(_queueName) && basicConsume(_queueName, false);
        if (result)
        {
            result = demux->mapChannel(_channel);
            if (result)
            {
                _demux = demux;
            }
            else
            {
                LDP_ERROR("RabbitMQRouterSource: failed to map channel: %d to demux", _channel);
            }
        }
        else
        {
            LDP_ERROR("RabbitMQRouterSource: failed to initialize source with queue: %s", _queueName.c_str());
        }
        return result;
    }

    bool subscribe(std::string_view topic_pattern, const Callback &callback) override
    {
        bool result(false);
        std::string queueName(_queueName);
        if (bindQueue(queueName, _exchangeName, std::string(topic_pattern)))
        {
            result = _demux->addSubscription(_channel, std::string(topic_pattern), callback);
            if (!result)
            {
                LDP_ERROR("RabbitMQRouterSource: failed to add subscription for topic pattern: %s on channel: %d", topic_pattern.data(), _channel);
            }
        }
        else
        {
            LDP_ERROR("RabbitMQRouterSource: failed to bind queue: %s to exchange: %s with routing key pattern: %s", queueName.c_str(), _exchangeName.c_str(), topic_pattern.data());
        }
        return result;
    }

    bool unsubscribe(std::string_view topic_pattern) override
    {
        bool result(false);
        std::string queueName(_queueName);
        if (unbindQueue(queueName, _exchangeName, std::string(topic_pattern)))
        {
            result = _demux->removeSubscription(_channel, std::string(topic_pattern));
            if (!result)
            {
                LDP_ERROR("RabbitMQRouterSource: failed to remove subscription for topic pattern: %s on channel: %d", topic_pattern.data(), _channel);
            }
        }
        else
        {
            LDP_ERROR("RabbitMQRouterSource: failed to unbind queue: %s from exchange: %s with routing key pattern: %s", queueName.c_str(), _exchangeName.c_str(), topic_pattern.data());
        }
        return result;
    }
};

class RabbitMQRouterSink : public LdpMessageRouterSink, public amqp::ElementBase
{
private:
    std::string _exchangeName;
public:
    RabbitMQRouterSink(amqp::Client *client, const std::string &exchangeName)
        : amqp::ElementBase(client), _exchangeName(exchangeName)
    {
    }

    bool publish(std::string_view topic, const uint8_t *data, size_t size) override
    {
        return basicPublish(_exchangeName, std::string(topic), data, size);
    }
};

class RabbitMQRouter : public ldp::MessageRouter, public amqp::PluginBase
{
private:
    std::string _exchangeName;
    std::unique_ptr<RabbitMQRouterDemux> _demux;

public:
    bool configure(const LdpConfig::Object &config) override
    {
        bool result(false);
        LdpConfig::ObjectReader reader(config);
        std::optional<LdpConfig::Object> connectionConfig = reader.getObject("connection");
        if (connectionConfig.has_value())
        {
            if(configureConnection(connectionConfig.value(), false))
            {
                std::optional<std::string> exchangeName = reader.getString("exchange_name");
                if (exchangeName.has_value())
                {
                    _exchangeName = exchangeName.value();
                    result = true;
                }
                else
                {
                    LDP_ERROR("RabbitMQRouter: missing 'exchange_name' configuration");
                }
            }
            else
            {
                LDP_ERROR("RabbitMQRouter: failed to configure connection");
            }
        }
        else
        {
            LDP_ERROR("RabbitMQRouter: missing 'connection' configuration");
        }
        return result;
    }

    LdpMessageRouterSource *createSource() override
    {
        std::unique_ptr<amqp::Client> client(createClient());
        std::unique_ptr<RabbitMQRouterSource> source;
        if (!_demux)
        {
            LDP_DEBUG("RabbitMQRouter: creating demux for the first createSource() call");
            _demux = std::make_unique<RabbitMQRouterDemux>(_connection);
        }
        if (_demux)
        {
            if (client)
            {
                source.reset(new RabbitMQRouterSource(client.release(), _exchangeName));
                if (!source->initialize(_demux.get()))
                {
                    LDP_ERROR("RabbitMQRouter: failed to initialize source");
                    source.reset();
                }
            }
        }
        return source.release();
    }

    LdpMessageRouterSink *createSink() override
    {
        std::unique_ptr<amqp::Client> client(createClient());
        std::unique_ptr<RabbitMQRouterSink> sink;
        if (client)
        {
            sink.reset(new RabbitMQRouterSink(client.release(), _exchangeName));
        }
        return sink.release();
    }
};

LDP_EXPORT_MESSAGE_ROUTER(RabbitMQRouter)