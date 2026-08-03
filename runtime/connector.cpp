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

LdpMessageQueue::Ptr ldprt::Connector::acquireMessageQueue(const std::string &name)
{
    return acquireResource<LdpMessageQueueFactory, LdpMessageQueue>("LdpMessageQueue", name);
}

LdpMessageRouter::Ptr ldprt::Connector::acquireMessageRouter(const std::string &name)
{
    return acquireResource<LdpMessageRouterFactory, LdpMessageRouter>("LdpMessageRouter", name);
}