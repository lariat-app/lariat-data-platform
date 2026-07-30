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