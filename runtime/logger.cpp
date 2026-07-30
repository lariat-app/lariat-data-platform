#include <runtime.hpp>

bool ldprt::Logger::open(const std::string& logPath, spdlog::level::level_enum level)
{
    bool result(false);
    if (logPath == "stderr")
    {
        _sink = std::make_shared<spdlog::sinks::ostream_sink_mt>(std::cerr);
    }
    else if (logPath == "stdout")
    {
        _sink = std::make_shared<spdlog::sinks::ostream_sink_mt>(std::cout);
    }
    else
    {
        _file.open(logPath, std::ios::out | std::ios::app);
        if (_file.is_open())
        {
            _sink = std::make_shared<spdlog::sinks::ostream_sink_mt>(_file);
        }
        else
        {
            std::cerr << "ldpx: failed to open log file: " << logPath << std::endl;
        }
    }
    if (_sink)
    {
        _logger = std::make_shared<spdlog::logger>("ldpx", _sink);
        _logger->set_level(level);
        result = true;
    }
    else
    {
        std::cerr << "ldpx: failed to create logger" << std::endl;
    }
    return result;
}

#define LDP_LOG(level, fmt) \
    if(level >= _level) \
    {\
        std::unique_ptr<char[]> dynamicBuffer; \
        char buffer[256];\
        std::string_view message; \
        size_t size; \
        va_list args; \
        va_start(args, fmt); \
        size = vsnprintf(buffer, sizeof(buffer), fmt, args); \
        va_end(args); \
        if (size >= sizeof(buffer)) \
        {\
            dynamicBuffer = std::make_unique<char[]>(size + 1); \
            va_start(args, fmt);\
            vsnprintf(dynamicBuffer.get(), size + 1, fmt, args); \
            va_end(args); \
            message = std::string_view(dynamicBuffer.get(), size); \
        }\
        else \
        { \
            message = std::string_view(buffer, size); \
        } \
        _logger->log(level, message); \
    }
    
void ldprt::Logger::trace(const char* fmt, ...)
{
    LDP_LOG(spdlog::level::trace, fmt);
}

void ldprt::Logger::debug(const char* fmt, ...)
{
    LDP_LOG(spdlog::level::debug, fmt);
}

void ldprt::Logger::info(const char* fmt, ...)
{
    LDP_LOG(spdlog::level::info, fmt);
}

void ldprt::Logger::warning(const char* fmt, ...)
{
    LDP_LOG(spdlog::level::warn, fmt);
}

void ldprt::Logger::error(const char* fmt, ...)
{
    LDP_LOG(spdlog::level::err, fmt);
}