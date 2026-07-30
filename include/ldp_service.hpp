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

#ifndef LDP_SERVICE_HPP
#define LDP_SERVICE_HPP

#include <ldp/common/system.hpp>
#include <ldp/resource/consumer.hpp>
#include <ldp/templates/service.ipp>

inline LdpLogger *g_serviceLogger = nullptr;

#define LDP_EXPORT_SERVICE(SERVICE)                                                                                            \
    struct SERVICE##FactoryImpl : public LdpServiceFactory                                                                     \
    {                                                                                                                          \
        SERVICE##FactoryImpl() = default;                                                                                      \
        ~SERVICE##FactoryImpl() = default;                                                                                     \
        LdpService *createObject(LdpConnector &connector, const LdpConfig::Object &settings, LdpLogger &logger) const override \
        {                                                                                                                      \
            LdpService *result(nullptr);                                                                                       \
            if (!g_serviceLogger)                                                                                              \
                g_serviceLogger = &logger;                                                                                     \
            std::unique_ptr<ldp::Service> object(new SERVICE());                                                               \
            if (object)                                                                                                        \
            {                                                                                                                  \
                if (object->connect(connector, settings))                                                                                \
                {                                                                                                              \
                    result = object.release();                                                                                 \
                }                                                                                                              \
                else                                                                                                           \
                {                                                                                                              \
                    logger.error("Failed to connect %s", #SERVICE);                                                            \
                }                                                                                                              \
            }                                                                                                                  \
            else                                                                                                               \
            {                                                                                                                  \
                logger.error("Failed to create %s", #SERVICE);                                                                 \
            }                                                                                                                  \
            return result;                                                                                                     \
        }                                                                                                                      \
        void destroyObject(LdpService *object) const override                                                                  \
        {                                                                                                                      \
            delete object;                                                                                                     \
        }                                                                                                                      \
    };                                                                                                                         \
    LDP_EXPORT_FACTORY(LdpServiceFactory, SERVICE##FactoryImpl)

#define LDP_ERROR(fmt, ...) g_serviceLogger->error(fmt, ##__VA_ARGS__)
#define LDP_WARNING(fmt, ...) g_serviceLogger->warning(fmt, ##__VA_ARGS__)
#define LDP_INFO(fmt, ...) g_serviceLogger->info(fmt, ##__VA_ARGS__)
#define LDP_DEBUG(fmt, ...) g_serviceLogger->debug(fmt, ##__VA_ARGS__)
#define LDP_TRACE(fmt, ...) g_serviceLogger->trace(fmt, ##__VA_ARGS__)

#endif