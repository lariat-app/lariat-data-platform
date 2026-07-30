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

#ifndef LDP_TEMPLATES_FIFO_IPP
#define LDP_TEMPLATES_FIFO_IPP

#include <ldp/core/fifo.hpp>
#include <ldp/framework/config.hpp>
#include <ldp/framework/logger.hpp>
#include <ldp/resource/provider.hpp>

namespace ldp
{
    struct Fifo : LdpFifo, LdpResourceProvider
    {
        Fifo() = default;
        LdpFifoSource::Ptr acquireSource() override
        {
            return std::unique_ptr<LdpFifoSource, std::function<void(LdpFifoSource *)>>(createSource(), [](LdpFifoSource *source)
                                                                                        { delete source; });
        }
        LdpFifoSink::Ptr acquireSink() override
        {
            return std::unique_ptr<LdpFifoSink, std::function<void(LdpFifoSink *)>>(createSink(), [](LdpFifoSink *sink)
                                                                                    { delete sink; });
        }
        virtual LdpFifoSource *createSource() = 0;
        virtual LdpFifoSink *createSink() = 0;
    };
}

#endif