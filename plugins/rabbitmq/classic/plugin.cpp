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
                amqp::Delivery delivery(_client->getConnection(), env.channel, env.delivery_tag);
                callback(static_cast<const uint8_t *>(env.message.body.bytes), env.message.body.len, delivery);
                amqp_destroy_envelope(&env);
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
    const std::string _exchangeName = "";
    std::string _queueName;
public:
    RabbitMQClassicSink(amqp::Client *client, const std::string &queueName)
        : amqp::ElementBase(client), _queueName(queueName)
    {
    }

    bool send(const uint8_t *data, size_t size) override
    {
        const bool result = basicPublish(_exchangeName, _queueName, data, size);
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
    const std::string _queueName;
public:
    bool configure(const LdpConfig &config) override
    {
        bool result(false);
        
        return result;
    }

    LdpMessageQueueSource *createSource() override
    {
        std::unique_ptr<amqp::Client> client = createClient();
        std::unique_ptr<RabbitMQClassicSource> source;
        if (client)
        {
            source = std::make_unique<RabbitMQClassicSource>(client.release(), _queueName);
            if (!source->basicConsume(_queueName))
            {
                LDP_ERROR("RabbitMQClassic: failed to start consuming from queue: %s", _queueName.c_str());
                source.reset();
            }
        }
        return source.release();
    }

    LdpMessageQueueSink *createSink() override
    {
        std::unique_ptr<amqp::Client> client = createClient();
        std::unique_ptr<RabbitMQClassicSink> sink;
        if (client)
        {
            sink = std::make_unique<RabbitMQClassicSink>(client.release(), _queueName);
        }
        return sink.release();
    }
};