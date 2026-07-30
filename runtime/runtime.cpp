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

#include <runtime.hpp>

bool ldprt::Runtime::initialize(const std::string &configPath, const std::string &serviceName)
{
    bool result(false);
    LdpConfig::Object rootConfig;
    if (readConfig(configPath, rootConfig))
    {
        LdpConfig::ObjectReader reader(rootConfig);
        LdpConfig::Object loggerConfig;
        if (readLoggerConfig(reader, serviceName, loggerConfig) && setupLogger(loggerConfig))
        {
            LdpConfig::Object resourcesConfig;
            if (readResourcesConfig(reader, resourcesConfig))
            {
                LdpConfig::Object serviceConfig;
                _connector.setup(resourcesConfig, _logger);
                _logger.info("ldprt::Runtime: initializing service \"%s\"", serviceName.c_str());
                result = readServiceConfig(reader, serviceName, serviceConfig) && setupService(serviceConfig);
            }
        }
    }
    return result;
}

int ldprt::Runtime::dispatch()
{
    _logger.info("ldprt::Runtime: dispatching service...");
    const int rc = _service->launch();
    _logger.info("ldprt::Runtime: service exited with status code: %d", rc);
    return rc;
}

void ldprt::Runtime::terminate(int signum)
{
    _logger.info("ldprt::Runtime: Received signal: %d, shutting down service...", signum);
    _service->shutdown();
}

bool ldprt::Runtime::readConfig(const std::string &configPath, LdpConfig::Object &rootConfig)
{
    bool result = _config.parse(configPath);
    if (result)
    {
        result = _config.getObject(rootConfig);
        if (!result)
        {
            std::cerr << "ldprt::Runtime: Failed to read root configuration object from file: " << configPath << std::endl;
        }
    }
    else
    {
        std::cerr << "ldprt::Runtime: Failed to parse configuration file: " << configPath << std::endl;
    }
    return result;
}

bool ldprt::Runtime::readLoggerConfig(LdpConfig::ObjectReader &reader, const std::string &serviceName, LdpConfig::Object &loggerConfig)
{
    bool result(false);
    LdpConfig::Object serviceConfigs;
    if (reader.getObject("services", serviceConfigs))
    {
        LdpConfig::ObjectReader serviceConfigsReader(serviceConfigs);
        LdpConfig::Object serviceConfig;
        if (serviceConfigsReader.getObject(serviceName, serviceConfig))
        {
            LdpConfig::ObjectReader serviceConfigReader(serviceConfig);
            result = serviceConfigReader.getObject("logger", loggerConfig);
            if (!result)
            {
                std::cerr << "ldprt::Runtime: Missing 'logger' configuration for service: " << serviceName << std::endl;
            }
        }
        else
        {
            std::cerr << "ldprt::Runtime: Missing configuration for service: " << serviceName << std::endl;
        }
    }
    else
    {
        std::cerr << "ldprt::Runtime: Missing 'services' configuration" << std::endl;
    }
    return result;
}

bool ldprt::Runtime::setupLogger(const LdpConfig::Object &loggerConfig)
{
    bool result(false);
    LdpConfig::ObjectReader loggerConfigReader(loggerConfig);
    std::string_view logPath;
    std::string_view logLevel;
    if (loggerConfigReader.getString("path", logPath) && loggerConfigReader.getString("level", logLevel))
    {
        spdlog::level::level_enum level = spdlog::level::info;
        if (logLevel == "trace")
        {
            level = spdlog::level::trace;
        }
        else if (logLevel == "debug")
        {
            level = spdlog::level::debug;
        }
        else if (logLevel == "info")
        {
            level = spdlog::level::info;
        }
        else if (logLevel == "warning")
        {
            level = spdlog::level::warn;
        }
        else if (logLevel == "error")
        {
            level = spdlog::level::err;
        }
        else
        {
            std::cerr << "ldprt::Runtime: Invalid log level: " << logLevel << ". Defaulting to 'info'." << std::endl;
        }
        result = _logger.open(std::string(logPath), level);
    }
    else
    {
        std::cerr << "ldprt::Runtime: Missing 'path' or 'level' in logger configuration" << std::endl;
    }
    return result;
}

bool ldprt::Runtime::readResourcesConfig(LdpConfig::ObjectReader &reader, LdpConfig::Object &resourcesConfig)
{
    bool result(false);
    result = reader.getObject("resources", resourcesConfig);
    if (!result)
    {
        _logger.error("ldprt::Runtime: missing 'resources' configuration");
    }
    return result;
}

bool ldprt::Runtime::readServiceConfig(LdpConfig::ObjectReader &reader, const std::string &serviceName, LdpConfig::Object &serviceConfig)
{
    bool result(false);
    LdpConfig::Object servicesConfig;
    if (reader.getObject("services", servicesConfig))
    {
        LdpConfig::ObjectReader servicesConfigReader(servicesConfig);
        result = servicesConfigReader.getObject(serviceName, serviceConfig);
        if (!result)
        {
            _logger.error("ldprt::Runtime: Missing configuration for service: {}", serviceName);
        }
    }
    else
    {
        _logger.error("ldprt::Runtime: Missing 'services' configuration");
    }
    return result;
}

bool ldprt::Runtime::setupService(const LdpConfig::Object &serviceConfig)
{
    bool result(false);
    LdpConfig::ObjectReader serviceConfigReader(serviceConfig);
    std::string_view moduleView;
    if (serviceConfigReader.getString("module", moduleView))
    {
        std::string moduleName(moduleView);
        std::string libraryPath("lib" + moduleName + ldprt::Library::Extension());
        if (_serviceModule.load<LdpServiceFactory>(libraryPath, _logger))
        {
            LdpConfig::Object serviceSettings;
            if (serviceConfigReader.getObject("settings", serviceSettings))
            {
                LdpServiceFactory *serviceFactory = _serviceModule.getFactory<LdpServiceFactory>(_logger);
                if (serviceFactory)
                {
                    _service = std::unique_ptr<LdpService, std::function<void(LdpService *)>>(serviceFactory->createObject(_connector, serviceSettings, _logger), [serviceFactory](LdpService *service)
                                                                                              { serviceFactory->destroyObject(service); });
                    result = (_service != nullptr);
                    if (!result)
                    {
                        _logger.error("ldprt::Runtime: Failed to create service object from factory in module: %s", moduleName);
                    }
                }
                else
                {
                    _logger.error("ldprt::Runtime: Failed to get service factory from module: %s", moduleName);
                }
            }
            else
            {
                _logger.error("ldprt::Runtime: Missing 'settings' configuration for service");
            }
        }
        else
        {
            _logger.error("ldprt::Runtime: Failed to load service module: %s", moduleName);
        }
    }
    else
    {
        _logger.error("ldprt::Runtime: Missing 'module' configuration for service");
    }
    return result;
}