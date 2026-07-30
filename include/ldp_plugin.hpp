#ifndef LDP_PLUGIN_HPP
#define LDP_PLUGIN_HPP

#include <ldp/common/system.hpp>
#include <ldp/resource/provider.hpp>
#include <ldp/templates/fifo.ipp>
#include <ldp/templates/blob.ipp>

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

#define LDP_ERROR(fmt,...) g_pluginLogger->error(fmt, ##__VA_ARGS__)
#define LDP_WARNING(fmt,...) g_pluginLogger->warning(fmt, ##__VA_ARGS__)
#define LDP_INFO(fmt,...) g_pluginLogger->info(fmt, ##__VA_ARGS__)
#define LDP_DEBUG(fmt,...) g_pluginLogger->debug(fmt, ##__VA_ARGS__)
#define LDP_TRACE(fmt,...) g_pluginLogger->trace(fmt, ##__VA_ARGS__)

#endif