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

#ifndef LDPRT_CONNECTOR_HPP
#define LDPRT_CONNECTOR_HPP

#include <ldp/resource/consumer.hpp>
#include <ldp/resource/provider.hpp>

#ifdef _WIN32
#include <Windows.h>
#define DLEXTENSION ".dll"
#define DLOPEN LoadLibraryA
#define DLCLOSE FreeLibrary
#define DLSYM GetProcAddress
using LibraryHandle = HINSTANCE__;
#else
#include <dlfcn.h>
#define DLEXTENSION ".so"
#define DLOPEN(path) dlopen(path, RTLD_LAZY)
#define DLCLOSE dlclose
#define DLSYM dlsym
using LibraryHandle = void;
#endif

#include <variant>

namespace ldprt
{
    class Library
    {
    private:
        void *getSymbol(const std::string &name);
        std::variant<std::monostate, LdpServiceFactory *, LdpFifoFactory *, LdpBlobStorageFactory*, LdpMessageQueueFactory *, LdpMessageRouterFactory *> _factory;
        std::unique_ptr<LibraryHandle, std::function<void(LibraryHandle*)>> _handle{nullptr, [](LibraryHandle* handle) { DLCLOSE(handle); }};

    public:
        static std::string Extension();
        Library() noexcept = default;
        Library(Library&&) noexcept = default;
        ~Library() = default;
        
        template <typename FactoryType>
        bool load(const std::string &path, LdpLogger &logger)
        {
            bool result(false);
            _handle.reset(DLOPEN(path.c_str()));
            if (_handle)
            {
                void *symbol = getSymbol("getFactory");
                if (symbol)
                {
                    std::function<FactoryType *()> getFactoryFunc = reinterpret_cast<FactoryType *(*)()>(symbol);
                    _factory = reinterpret_cast<FactoryType *>(getFactoryFunc());
                    result = std::holds_alternative<FactoryType *>(_factory);
                }
                else
                {
                    logger.error("Failed to get symbol 'getFactory' from library: %s", path.c_str());
                }
            }
            else
            {
                logger.error("Failed to load library: %s", path.c_str());
            }
            return result;
        }

        template <typename FactoryType>
        FactoryType *getFactory(LdpLogger &logger) const
        {
            FactoryType *factory = nullptr;
            if (std::holds_alternative<FactoryType *>(_factory))
            {
                factory = std::get<FactoryType *>(_factory);
            }
            else
            {
                logger.error("Failed to get factory of type: %s", typeid(FactoryType).name());
            }
            return factory;
        }
    };

    class Connector : public LdpConnector
    {
    private:
        template <typename Factory, typename Resource>
        std::unique_ptr<Resource, std::function<void(Resource*)>> acquireResource(const std::string& type, const std::string &name)
        {
            _logger->info("ldprt::Connector: acquiring %s resource: %s", type.c_str(), name.c_str());
            std::unique_ptr<Resource, std::function<void(Resource*)>> result(nullptr, [](Resource *resource) {});
            std::optional<LdpConfig::Object> resourceConfig = _resourceConfigsReader->getObject(name);
            if (resourceConfig.has_value())
            {
                LdpConfig::ObjectReader resourceConfigReader(resourceConfig.value());
                std::optional<std::string> provider;
                provider = resourceConfigReader.getString("provider");
                if (provider.has_value())
                {
                    std::optional<LdpConfig::Object> properties = resourceConfigReader.getObject("properties");
                    if (properties.has_value())
                    {
                        Library *plugin = getLibrary<Factory>(provider.value());
                        if (plugin)
                        {
                            Factory *factory = plugin->getFactory<Factory>(*_logger);
                            if (factory)
                            {
                                result = std::unique_ptr<Resource, std::function<void(Resource*)>>(
                                    factory->createObject(properties.value(), *_logger), [factory](Resource* resource)
                                {
                                    factory->destroyObject(resource);
                                });
                            }
                            else
                            {
                                _logger->error("ldprt::Connector: failed to get factory for provider: %s", provider.value().c_str());
                            }
                        }
                        else
                        {
                            _logger->error("ldprt::Connector: failed to find Library for provider: %s", provider.value().c_str());
                        }
                    }
                    else
                    {
                        _logger->error("ldprt::Connector: missing 'properties' object for resource: %s", name.c_str());
                    }
                }
                else
                {
                    _logger->error("ldprt::Connector: missing 'provider' string for resource: %s", name.c_str());
                }
            }
            return result;
        }

        template<typename Factory>
        Library *getLibrary(const std::string &providerName)
        {
            Library *result = findLibrary(providerName);
            if (!result)
            {
                std::string libraryPath("libldp_" + providerName + Library::Extension());
                result = loadLibrary<Factory>(providerName, libraryPath);
            }
            return result;
        }
        Library *findLibrary(const std::string &providerName);
        template <typename Factory>
        Library *loadLibrary(const std::string &providerName, const std::string &libraryPath)
        {
            Library *result(nullptr);
            Library plugin;
            if (plugin.load<Factory>(libraryPath, *_logger))
            {
                _plugins.emplace(providerName, std::move(plugin));
                result = &_plugins.at(providerName);
            }
            else
            {
                _logger->error("ldprt::Connector: failed to load Library for provider: %s from library: %s", providerName.c_str(), libraryPath.c_str());
            }
            return result;
        }

        LdpConfig::Object _resourceConfigs;
        std::unique_ptr<LdpConfig::ObjectReader> _resourceConfigsReader;
        LdpLogger *_logger{nullptr};
        std::unordered_map<std::string, Library> _plugins;
    public:
        Connector() = default;
        ~Connector() = default;
        void setup(const LdpConfig::Object& resourceConfigs, LdpLogger &logger);
        LdpFifo::Ptr acquireFifo(const std::string &name) override;
        LdpBlobStorage::Ptr acquireBlobStorage(const std::string &name) override;
        LdpMessageQueue::Ptr acquireMessageQueue(const std::string &name) override;
        LdpMessageRouter::Ptr acquireMessageRouter(const std::string &name) override;
    };
}

#endif