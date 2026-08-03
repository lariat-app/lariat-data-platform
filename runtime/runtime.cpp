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
    std::optional<LdpConfig::Object> serviceConfigs = reader.getObject("services");
    if (serviceConfigs.has_value())
    {
        LdpConfig::ObjectReader serviceConfigsReader(serviceConfigs.value());
        std::optional<LdpConfig::Object> serviceConfig = serviceConfigsReader.getObject(serviceName);
        if (serviceConfig.has_value())
        {
            LdpConfig::ObjectReader serviceConfigReader(serviceConfig.value());
            std::optional<LdpConfig::Object> loggerConfigTemp = serviceConfigReader.getObject("logger");
            if (loggerConfigTemp.has_value())
            {
                result = true;
                loggerConfig = loggerConfigTemp.value();
            }
            else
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
    std::optional<std::string> logPath = loggerConfigReader.getString("path");
    std::optional<std::string> logLevel = loggerConfigReader.getString("level");
    if (logPath.has_value() && logLevel.has_value())
    {
        const std::string &levelStr = logLevel.value();
        spdlog::level::level_enum level = spdlog::level::info;
        if (levelStr == "trace")
        {
            level = spdlog::level::trace;
        }
        else if (levelStr == "debug")
        {
            level = spdlog::level::debug;
        }
        else if (levelStr == "info")
        {
            level = spdlog::level::info;
        }
        else if (levelStr == "warning")
        {
            level = spdlog::level::warn;
        }
        else if (levelStr == "error")
        {
            level = spdlog::level::err;
        }
        else
        {
            std::cerr << "ldprt::Runtime: Invalid log level: " << levelStr << ". Defaulting to 'info'." << std::endl;
        }
        result = _logger.open(logPath.value(), level);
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
    std::optional<LdpConfig::Object> resourcesConfigOpt = reader.getObject("resources");
    if (resourcesConfigOpt.has_value())
    {
        resourcesConfig = resourcesConfigOpt.value();
        result = true;
    }
    else
    {
        _logger.error("ldprt::Runtime: missing 'resources' configuration");
    }
    return result;
}

bool ldprt::Runtime::readServiceConfig(LdpConfig::ObjectReader &reader, const std::string &serviceName, LdpConfig::Object &serviceConfig)
{
    bool result(false);
    std::optional<LdpConfig::Object> servicesConfigOpt = reader.getObject("services");
    if (servicesConfigOpt.has_value())
    {
        LdpConfig::ObjectReader servicesConfigReader(servicesConfigOpt.value());
        std::optional<LdpConfig::Object> serviceConfigOpt = servicesConfigReader.getObject(serviceName);
        if (serviceConfigOpt.has_value())
        {
            serviceConfig = serviceConfigOpt.value();
            result = true;
        }
        else
        {
            _logger.error("ldprt::Runtime: Missing configuration for service: %s", serviceName.c_str());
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
    std::optional<std::string> moduleOpt = serviceConfigReader.getString("module");
    if (moduleOpt.has_value())
    {
        std::string moduleName(moduleOpt.value());
        std::string libraryPath("lib" + moduleName + ldprt::Library::Extension());
        if (_serviceModule.load<LdpServiceFactory>(libraryPath, _logger))
        {
            std::optional<LdpConfig::Object> serviceSettingsOpt = serviceConfigReader.getObject("settings");
            if (serviceSettingsOpt.has_value())
            {
                LdpConfig::Object &serviceSettings = serviceSettingsOpt.value();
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