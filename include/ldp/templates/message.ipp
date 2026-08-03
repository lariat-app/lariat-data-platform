#ifndef LDP_TEMPLATES_MESSAGE_IPP
#define LDP_TEMPLATES_MESSAGE_IPP

#include <ldp/core/message.hpp>
#include <ldp/framework/config.hpp>
#include <ldp/framework/logger.hpp>
#include <ldp/resource/provider.hpp>

namespace ldp
{
    struct MessageQueue : LdpMessageQueue, LdpResourceProvider
    {
        MessageQueue() = default;
        LdpMessageQueueSource::Ptr acquireSource() override
        {
            return std::unique_ptr<LdpMessageQueueSource, std::function<void(LdpMessageQueueSource *)>>(createSource(), [](LdpMessageQueueSource *source)
                                                                                                        { delete source; });
        }
        LdpMessageQueueSink::Ptr acquireSink() override
        {
            return std::unique_ptr<LdpMessageQueueSink, std::function<void(LdpMessageQueueSink *)>>(createSink(), [](LdpMessageQueueSink *sink)
                                                                                                    { delete sink; });
        }
        virtual LdpMessageQueueSource *createSource() = 0;
        virtual LdpMessageQueueSink *createSink() = 0;
    };

    struct MessageRouter : LdpMessageRouter, LdpResourceProvider
    {
        MessageRouter() = default;
        LdpMessageRouterSource::Ptr acquireSource() override
        {
            return std::unique_ptr<LdpMessageRouterSource, std::function<void(LdpMessageRouterSource *)>>(createSource(), [](LdpMessageRouterSource *source)
                                                                                                            { delete source; });
        }
        LdpMessageRouterSink::Ptr acquireSink() override
        {
            return std::unique_ptr<LdpMessageRouterSink, std::function<void(LdpMessageRouterSink *)>>(createSink(), [](LdpMessageRouterSink *sink)
                                                                                                        { delete sink; });
        }
        virtual LdpMessageRouterSource *createSource() = 0;
        virtual LdpMessageRouterSink *createSink() = 0;
    };
}

#endif