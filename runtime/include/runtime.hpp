/* Lariat Data Platform
 *
 * Copyright (C) 2026 Lariat.app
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