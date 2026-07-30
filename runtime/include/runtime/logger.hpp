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

#ifndef LDPRT_LOGGER_HPP
#define LDPRT_LOGGER_HPP

#include <ldp/framework/logger.hpp>

#include <spdlog/sinks/ostream_sink.h>
#include <spdlog/spdlog.h>

#include <iostream>
#include <fstream>

namespace ldprt
{
    class Logger : public LdpLogger
    {
    public:
        Logger() = default;
        ~Logger() = default;
        bool open(const std::string& logPath, spdlog::level::level_enum level);
        void trace(const char* fmt, ...) override;
        void debug(const char* fmt, ...) override;
        void info(const char* fmt, ...) override;
        void warning(const char* fmt, ...) override;
        void error(const char* fmt, ...) override;
    private:
        std::ofstream _file;
        std::shared_ptr<spdlog::sinks::ostream_sink_mt> _sink;
        std::shared_ptr<spdlog::logger> _logger;
        spdlog::level::level_enum _level;
    };
}

#endif // LDPRT_LOGGER_HPP