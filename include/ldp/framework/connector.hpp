#ifndef LDP_FRAMEWORK_CONNECTOR_HPP
#define LDP_FRAMEWORK_CONNECTOR_HPP

#include <ldp/core/fifo.hpp>
#include <ldp/core/blob.hpp>

struct LdpConnector
{
    virtual LdpFifo::Ptr acquireFifo(const std::string &name) = 0;
    virtual LdpBlobStorage::Ptr acquireBlobStorage(const std::string &name) = 0;
};

#endif