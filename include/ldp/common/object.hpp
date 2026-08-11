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

#ifndef LDP_COMMON_OBJECT_HPP
#define LDP_COMMON_OBJECT_HPP

#include <chrono>
#include <condition_variable>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <string_view>
#include <vector>

#include <cstdint>

template <typename T>
struct LdpObject
{
    using Ptr = std::unique_ptr<T, std::function<void(T *)>>;
    virtual ~LdpObject() = default;
};

template <typename T>
class LdpObjectPool
{
public:
    static_assert(std::is_base_of_v<LdpObject<T>, T>, "T must derive from LdpObject<T>");
    using Ptr = std::unique_ptr<LdpObjectPool<T>>;
    LdpObjectPool() = default;
    virtual ~LdpObjectPool() = default;
    template <class Rep, class Period>
    typename T::Ptr acquire(const std::chrono::duration<Rep, Period> &timeout)
    {
        typename T::Ptr result;
        const std::optional<size_t> index = pop(timeout);
        if (index.has_value())
        {
            result = std::unique_ptr<T, std::function<void(T *)>>(
                _objects[index.value()].get(),
                [this, index](T *obj)
                { push(index.value()); });
        }
        return result;
    }
protected:
    template <typename Factory, std::unique_ptr<T, std::function<void(T *)>> (Factory::*CreateMethod)()>
    bool initialize(size_t size, Factory *factory)
    {
        bool result(true);
        _objects.reserve(size);
        while(_objects.size() < size && result)
        {
            typename T::Ptr obj = (factory->*CreateMethod)();
            if (obj)
            {
                _objects.push_back(std::move(obj));
                push(_objects.size() - 1);
            }
            else
            {
                result = false;
            }
        }
        return result;
    }
private:
    template <class Rep, class Period>
    std::optional<size_t> pop(const std::chrono::duration<Rep, Period> &timeout)
    {
        std::optional<size_t> result;
        std::unique_lock<std::mutex> lock(_mutex);
        _ready.wait_for(lock, timeout, [this]
                        { return !_indices.empty(); });
        if (!_indices.empty())
        {
            result = _indices.front();
            _indices.pop();
        }
        return result;
    }

    void push(size_t index)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _indices.push(index);
        _ready.notify_one();
    }

    std::mutex _mutex;
    std::queue<size_t> _indices;
    std::condition_variable _ready;
    std::vector<typename T::Ptr> _objects;
};

template <typename T, typename Factory, std::unique_ptr<T, std::function<void(T *)>> (Factory::*CreateMethod)()>
class LdpObjectPoolBuilder : public LdpObjectPool<T>
{
private:
    Factory *_factory;
    LdpObjectPoolBuilder(Factory *factory) : _factory(factory) {}
    bool fill(size_t size)
    {
        return this->template initialize<Factory, CreateMethod>(size, _factory);
    }
public:
    ~LdpObjectPoolBuilder() = default;
    static typename LdpObjectPool<T>::Ptr build(size_t size, Factory *factory)
    {
        std::unique_ptr<LdpObjectPoolBuilder<T, Factory, CreateMethod>> builder(new LdpObjectPoolBuilder<T, Factory, CreateMethod>(factory));
        if (!builder->fill(size))
        {
            builder.reset();
        }
        return builder;
    }
};

#endif