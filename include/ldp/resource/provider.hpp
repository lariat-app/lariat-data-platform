#ifndef LDP_RESOURCE_PROVIDER_HPP
#define LDP_RESOURCE_PROVIDER_HPP

#include <ldp/framework/config.hpp>
#include <ldp/framework/logger.hpp>
#include <ldp/core/blob.hpp>
#include <ldp/core/fifo.hpp>

struct LdpResourceProvider
{
    virtual bool configure(const LdpConfig::Object &config) = 0;
};

struct LdpFifoFactory
{
    virtual LdpFifo *createObject(const LdpConfig::Object &config, LdpLogger &logger) const = 0;
    virtual void destroyObject(LdpFifo *fifo) const = 0;
};

struct LdpBlobStorageFactory
{
    virtual LdpBlobStorage *createObject(const LdpConfig::Object &config, LdpLogger &logger) const = 0;
    virtual void destroyObject(LdpBlobStorage *storage) const = 0;
};

#endif