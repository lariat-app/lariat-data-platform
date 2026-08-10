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

class RabbitMQClassicSource : public LdpMessageQueueSource, public amqp::ElementBase
{
private:
    std::string _queueName;

public:
    RabbitMQClassicSource(amqp::Client *client, const std::string &queueName)
        : amqp::ElementBase(client), _queueName(queueName)
    {
    }

    bool poll(const Callback &callback, std::chrono::milliseconds timeout) override
    {
        std::optional<amqp_envelope_t> envelope;
        const bool result = read(envelope, timeout);
        if (result)
        {
            if (envelope.has_value())
            {
                amqp_envelope_t &env = envelope.value();
                amqp::Delivery delivery(_client->getConnection().getState(), env.channel, env.delivery_tag);
                callback(static_cast<const uint8_t *>(env.message.body.bytes), env.message.body.len, delivery);
                amqp_destroy_envelope(&env);
            }
            else
            {
                LDP_TRACE("RabbitMQClassicSource: no message received from queue: %s", _queueName.c_str());
            }
        }
        else
        {
            LDP_ERROR("RabbitMQClassicSource: failed to read message from queue: %s", _queueName.c_str());
        }
        return result;
    }
};

class RabbitMQClassicSink : public LdpMessageQueueSink, public amqp::ElementBase
{
private:
    std::string _queueName;

public:
    RabbitMQClassicSink(amqp::Client *client, const std::string &queueName)
        : amqp::ElementBase(client), _queueName(queueName)
    {
    }

    bool send(const uint8_t *data, size_t size) override
    {
        const bool result = basicPublish(_defaultExchangeName, _queueName, data, size);
        if (!result)
        {
            LDP_ERROR("RabbitMQClassicSink: failed to send message to queue: %s", _queueName.c_str());
        }
        return result;
    }
};

class RabbitMQClassic : public ldp::MessageQueue, public amqp::PluginBase
{
private:
    std::string _queueName;

public:
    bool configure(const LdpConfig::Object &config) override
    {
        bool result(false);
        LdpConfig::ObjectReader reader(config);
        std::optional<LdpConfig::Object> connectionConfig = reader.getObject("connection");
        if (connectionConfig.has_value())
        {
            result = configureConnection(connectionConfig.value(), true);
            if (result)
            {
                std::optional<std::string> queueName = reader.getString("queue_name");
                result = queueName.has_value();
                if (result)
                {
                    _queueName = queueName.value();
                }
                else
                {
                    LDP_ERROR("RabbitMQClassic: missing 'queue_name' configuration");
                }
            }
            else
            {
                LDP_ERROR("RabbitMQClassic: failed to configure connection");
            }
        }
        else
        {
            LDP_ERROR("RabbitMQClassic: missing 'connection' configuration");
        }
        return result;
    }

    LdpMessageQueueSource *createSource() override
    {
        std::unique_ptr<amqp::Client> client(createClient());
        std::unique_ptr<RabbitMQClassicSource> source;
        if (client)
        {
            source.reset(new RabbitMQClassicSource(client.release(), _queueName));
            if (!source->findQueue(_queueName) || !source->basicConsume(_queueName, false))
            {
                LDP_ERROR("RabbitMQClassic: failed to initialize source");
                source.reset();
            }
        }
        return source.release();
    }

    LdpMessageQueueSink *createSink() override
    {
        std::unique_ptr<amqp::Client> client(createClient());
        std::unique_ptr<RabbitMQClassicSink> sink;
        if (client)
        {
            sink.reset(new RabbitMQClassicSink(client.release(), _queueName));
            if (!sink->findQueue(_queueName))
            {
                LDP_ERROR("RabbitMQClassic: failed to initialize sink");
                sink.reset();
            }
        }
        return sink.release();
    }
};

LDP_EXPORT_MESSAGE_QUEUE(RabbitMQClassic)