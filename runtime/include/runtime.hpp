#ifndef LDPRT_RUNTIME_HPP
#define LDPRT_RUNTIME_HPP

#include <runtime/config.hpp>
#include <runtime/connector.hpp>
#include <runtime/logger.hpp>

namespace ldprt
{
    class Runtime
    {
    private:
        ldprt::Config _config;
        ldprt::Logger _logger;
        ldprt::Connector _connector;
        ldprt::Library _serviceModule;
        LdpService::Ptr _service;
        bool readConfig(const std::string &configPath, LdpConfig::Object& rootConfig);
        bool readLoggerConfig(LdpConfig::ObjectReader &reader, const std::string& serviceName, LdpConfig::Object& loggerConfig);
        bool setupLogger(const LdpConfig::Object& loggerConfig);
        bool readResourcesConfig(LdpConfig::ObjectReader &reader,LdpConfig::Object& resourcesConfig);
        bool readServiceConfig(LdpConfig::ObjectReader &reader, const std::string &serviceName, LdpConfig::Object& serviceConfig);
        bool setupService(const LdpConfig::Object& serviceConfig);
    public:
        Runtime() = default;
        ~Runtime() = default;
        bool initialize(const std::string &configPath, const std::string &serviceName);
        int dispatch();
        void terminate(int signum);
    };
}

#endif