/*
 * Copyright (c) 2026 Lariat.app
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

#ifndef LDP_CORE_MESSAGE_HPP
#define LDP_CORE_MESSAGE_HPP

/**
 * @file ldp/core/message.hpp
 * @brief Defines the LdpMessageQueue and LdpMessageRouter interfaces for message queue and
 * message router operations, along with related structures.
 * @author John R Patek Sr <johnpatek2@gmail.com>
 */

#include <ldp/common/object.hpp>

struct LdpMessageDelivery
{
    virtual void acknowledge() = 0;
    virtual void reject(bool requeue = true) = 0;
};

struct LdpMessageQueueSource : LdpObject<LdpMessageQueueSource> {
    using Callback = std::function<void(
        const uint8_t *data,
        size_t size, 
        LdpMessageDelivery& delivery
    )>;
    virtual bool poll(const Callback& callback, std::chrono::milliseconds timeout) = 0;
};

struct LdpMessageQueueSink : LdpObject<LdpMessageQueueSink> {
    virtual bool send(const uint8_t *data, size_t size) = 0;
};

struct LdpMessageRouterSource : LdpObject<LdpMessageRouterSource> {
    using Callback = std::function<void(
        std::string_view topic,
        const uint8_t *data, 
        size_t size,
        LdpMessageDelivery& delivery
    )>;
    virtual bool subscribe(std::string_view topic_pattern, const Callback& callback) = 0;
    virtual bool unsubscribe(std::string_view topic_pattern) = 0;
};

struct LdpMessageRouterSink : LdpObject<LdpMessageRouterSink> {
    virtual bool publish(std::string_view topic, const uint8_t *data, size_t size) = 0;
};

struct LdpMessageQueue : LdpObject<LdpMessageQueue> {
    using SourcePool = LdpObjectPool<LdpMessageQueueSource>;
    using SinkPool = LdpObjectPool<LdpMessageQueueSink>;
    
    virtual LdpMessageQueueSource::Ptr acquireSource() = 0;
    virtual LdpMessageQueueSink::Ptr acquireSink() = 0;
    
    SourcePool::Ptr sourcePool(size_t size)
    {
        return LdpObjectPoolBuilder<LdpMessageQueueSource, LdpMessageQueue,  &LdpMessageQueue::acquireSource>::build(size, this);
    }
    
    SinkPool::Ptr sinkPool(size_t size)
    {
        return LdpObjectPoolBuilder<LdpMessageQueueSink, LdpMessageQueue, &LdpMessageQueue::acquireSink>::build(size, this);
    }
};

struct LdpMessageRouter : LdpObject<LdpMessageRouter> {
    using SourcePool = LdpObjectPool<LdpMessageRouterSource>;

    virtual LdpMessageRouterSource::Ptr acquireSource() = 0;
    virtual LdpMessageRouterSink::Ptr acquireSink() = 0;

    SourcePool::Ptr sourcePool(size_t size)
    {
        return LdpObjectPoolBuilder<LdpMessageRouterSource, LdpMessageRouter,  &LdpMessageRouter::acquireSource>::build(size, this);
    }
};

#endif