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

#ifndef LDP_PLUGIN_HPP
#define LDP_PLUGIN_HPP

#include <ldp/common/system.hpp>
#include <ldp/resource/provider.hpp>
#include <ldp/templates/fifo.ipp>
#include <ldp/templates/blob.ipp>
#include <ldp/templates/message.ipp>

inline LdpLogger *g_pluginLogger = nullptr;

#define LDP_EXPORT_PLUGIN(INTERFACE, TEMPLATE, OBJECT) \
    struct INTERFACE##FactoryImpl : public INTERFACE##Factory \
    { \
        INTERFACE##FactoryImpl() = default; \
        ~INTERFACE##FactoryImpl() = default; \
        INTERFACE *createObject(const LdpConfig::Object &config, LdpLogger &logger) const override \
        { \
            INTERFACE *result(nullptr); \
            if (!g_pluginLogger) \
                g_pluginLogger = &logger; \
            std::unique_ptr<TEMPLATE> object(new OBJECT()); \
            if (object) \
            { \
                if (object->configure(config)) \
                { \
                    result = object.release(); \
                } \
                else \
                { \
                    logger.error("Failed to configure %s", #OBJECT); \
                } \
            } \
            else \
            { \
                logger.error("Failed to create %s", #OBJECT); \
            } \
            return result; \
        } \
        void destroyObject(INTERFACE *object) const override \
        { \
            delete object; \
        } \
    };\
    LDP_EXPORT_FACTORY(INTERFACE##Factory, INTERFACE##FactoryImpl)

#define LDP_EXPORT_FIFO(FIFO_TYPE) LDP_EXPORT_PLUGIN(LdpFifo, ldp::Fifo, FIFO_TYPE)
#define LDP_EXPORT_BLOB_STORAGE(BLOB_STORAGE_TYPE) LDP_EXPORT_PLUGIN(LdpBlobStorage, ldp::BlobStorage, BLOB_STORAGE_TYPE)
#define LDP_EXPORT_MESSAGE_QUEUE(MESSAGE_QUEUE_TYPE) LDP_EXPORT_PLUGIN(LdpMessageQueue, ldp::MessageQueue, MESSAGE_QUEUE_TYPE)
#define LDP_EXPORT_MESSAGE_ROUTER(MESSAGE_ROUTER_TYPE) LDP_EXPORT_PLUGIN(LdpMessageRouter, ldp::MessageRouter, MESSAGE_ROUTER_TYPE)

#define LDP_ERROR(fmt,...) g_pluginLogger->error(fmt, ##__VA_ARGS__)
#define LDP_WARNING(fmt,...) g_pluginLogger->warning(fmt, ##__VA_ARGS__)
#define LDP_INFO(fmt,...) g_pluginLogger->info(fmt, ##__VA_ARGS__)
#define LDP_DEBUG(fmt,...) g_pluginLogger->debug(fmt, ##__VA_ARGS__)
#define LDP_TRACE(fmt,...) g_pluginLogger->trace(fmt, ##__VA_ARGS__)

#endif