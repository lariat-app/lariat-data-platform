#include <ldp_plugin.hpp>
#include <rabbitmq-c/amqp.h>

#include <memory>
#include <optional>

namespace amqp
{
    class Connection
    {
    private:
        std::unique_ptr<amqp_connection_state_t_, decltype(&amqp_destroy_connection)> _connection{amqp_new_connection(), &amqp_destroy_connection};
        amqp_socket_t *_socket;
        amqp_basic_properties_t _basicProperties;
    public:
        struct OpenParams
        {
            std::string host;
            uint16_t port;
        };
        struct LoginParams
        {
            std::optional<std::string> virtualHost;
            std::optional<int> channelMax;
            std::optional<int> frameMax;
            std::string username;
            std::string password;
            bool persistent;
        };
        Connection() = default;
        ~Connection() = default;
        bool open(const OpenParams& params);
        bool login(const LoginParams& params);
        bool acquireChannel(amqp_channel_t& channel);
        void releaseChannel(amqp_channel_t channel);
        amqp_connection_state_t getState() const;
        amqp_basic_properties_t *getBasicProperties() const;
    };

    class Client
    {
    private:
        Connection& _connection;
        amqp_channel_t _channel;
        
    public:
        Client(Connection& connection, amqp_channel_t channel);
        ~Client();
        amqp_connection_state_t getConnection() const;
        amqp_channel_t getChannel() const;
        amqp_basic_properties_t *getProperties() const;
    };

    class Delivery : public LdpMessageDelivery
    {
    private:
        amqp_connection_state_t _connection;
        amqp_channel_t _channel;
        uint64_t _deliveryTag;
    public:
        Delivery(amqp_connection_state_t connection, amqp_channel_t channel, uint64_t deliveryTag);
        void acknowledge() override;
        void reject() override;
    };

    class ElementBase
    {
    protected:
        std::unique_ptr<Client> _client;
    public:
        ElementBase(Client* client);
        virtual ~ElementBase() = default;
        bool basicPublish(const std::string& exchange, const std::string& routingKey, const uint8_t* data, size_t size);
        bool basicConsume(const std::string& queueName);
        bool read(std::optional<amqp_envelope_t>& envelope, std::chrono::milliseconds timeout);

        bool bindQueue(const std::string& queueName, const std::string& exchangeName, const std::string& routingKeyPattern);
        bool unbindQueue(const std::string& queueName, const std::string& exchangeName, const std::string& routingKeyPattern);
    };

    class PluginBase
    {
    private:
        Connection _connection;
    protected:
        PluginBase() = default;
        virtual ~PluginBase() = default;
        bool configureConnection(const LdpConfig& config);
        std::unique_ptr<Client> createClient();
    };
}