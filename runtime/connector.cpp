#include <runtime.hpp>

std::string ldprt::Library::Extension()
{
    return DLEXTENSION;
}

void *ldprt::Library::getSymbol(const std::string &name)
{
    void *result(nullptr);
    if (_handle)
    {
        result = DLSYM(_handle.get(), name.c_str());
    }
    return result;
}

ldprt::Library *ldprt::Connector::findLibrary(const std::string &providerName)
{
    Library *result(nullptr);
    auto it = _plugins.find(providerName);
    if (it != _plugins.end())
    {
        result = &(it->second);
    }
    return result;
}

void ldprt::Connector::setup(const LdpConfig::Object& resourceConfigs, LdpLogger &logger)
{
    _resourceConfigs = resourceConfigs;
    _logger = &logger;
    _resourceConfigsReader = std::make_unique<LdpConfig::ObjectReader>(_resourceConfigs);
}

LdpFifo::Ptr ldprt::Connector::acquireFifo(const std::string &name)
{
    return acquireResource<LdpFifoFactory, LdpFifo>("LdpFifo", name);
}

LdpBlobStorage::Ptr ldprt::Connector::acquireBlobStorage(const std::string &name)
{
    return acquireResource<LdpBlobStorageFactory, LdpBlobStorage>("LdpBlobStorage", name);
}