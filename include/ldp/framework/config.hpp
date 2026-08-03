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

#ifndef LDP_FRAMEWORK_CONFIG_HPP
#define LDP_FRAMEWORK_CONFIG_HPP

#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

enum class LdpConfigType
{
    Null,
    Boolean,
    Integer,
    Float,
    String,
    Array,
    Object
};

struct LdpConfig
{
    using Array = std::vector<const LdpConfig *>;
    using ArrayItemCallback = std::function<void(const LdpConfig *)>;
    using Object = std::map<std::string, const LdpConfig *>;
    using ObjectItemCallback = std::function<void(const std::string_view &, const LdpConfig *)>;
    virtual LdpConfigType getType() const = 0;
    virtual bool getInt(int &value) const = 0;
    virtual bool getFloat(float &value) const = 0;
    virtual bool getString(std::string_view &value) const = 0;
    virtual bool getBool(bool &value) const = 0;
    virtual bool getArrayItems(const ArrayItemCallback &callback) const = 0;
    virtual bool getObjectItems(const ObjectItemCallback &callback) const = 0;
    bool getArray(Array &out) const
    {
        return getArrayItems([&out](const LdpConfig *item)
                             { out.push_back(item); });
    }
    bool getObject(Object &out) const
    {
        return getObjectItems([&out](const std::string_view &key, const LdpConfig *value)
                              { out.emplace(key, value); });
    }
    class ObjectReader
    {
    public:
        ObjectReader(const Object &object) : _object(object) {}
        std::optional<int> getInt(const std::string_view &key) const
        {
            const LdpConfig *config(nullptr);
            std::optional<int> result(std::nullopt);
            int value;
            if (getItem(key, &config) && config->getInt(value))
            {
                result = value;
            }
            return result;
        }
        std::optional<float> getFloat(const std::string_view &key) const
        {
            const LdpConfig *config(nullptr);
            std::optional<float> result(std::nullopt);
            float value;
            if (getItem(key, &config) && config->getFloat(value))
            {
                result = value;
            }
            return result;
        }
        std::optional<std::string> getString(const std::string_view &key) const
        {
            const LdpConfig *config(nullptr);
            std::optional<std::string> result(std::nullopt);
            std::string_view temp;
            if (getItem(key, &config) && config->getString(temp))
            {
                result = std::string(temp);
            }
            return result;
        }
        std::optional<bool> getBool(const std::string_view &key) const
        {
            const LdpConfig *config(nullptr);
            std::optional<bool> result(std::nullopt);
            bool value;
            if (getItem(key, &config) && config->getBool(value))
            {
                result = value;
            }
            return result;
        }
        std::optional<Array> getArray(const std::string_view &key) const
        {
            const LdpConfig *config(nullptr);
            std::optional<Array> result(std::nullopt);
            Array value;
            if (getItem(key, &config) && config->getArray(value))
            {
                result = value;
            }
            return result;
        }
        std::optional<Object> getObject(const std::string_view &key) const
        {
            const LdpConfig *config(nullptr);
            std::optional<Object> result(std::nullopt);
            Object value;
            if (getItem(key, &config) && config->getObject(value))
            {
                result = value;
            }
            return result;
        }
        bool hasKey(const std::string_view &key) const
        {
            const LdpConfig *config(nullptr);
            return getItem(key, &config);
        }
        bool getItem(const std::string_view &key, const LdpConfig **value) const
        {
            bool result(false);
            auto it = _object.find(std::string(key));
            if (it != _object.end())
            {
                *value = it->second;
                result = true;
            }
            return result;
        }

    private:
        const Object &_object;
    };

    class ArrayReader
    {
    public:
        ArrayReader(const Array &array) : _array(array) {}
        std::optional<int> getInt(size_t index) const
        {
            const LdpConfig *config(nullptr);
            std::optional<int> result(std::nullopt);
            int value;
            if (getItem(index, &config) && config->getInt(value))
            {
                result = value;
            }
            return result;
        }

        std::optional<float> getFloat(size_t index) const
        {
            const LdpConfig *config(nullptr);
            std::optional<float> result(std::nullopt);
            float value;
            if (getItem(index, &config) && config->getFloat(value))
            {
                result = value;
            }
            return result;
        }

        std::optional<std::string> getString(size_t index) const
        {
            const LdpConfig *config(nullptr);
            std::optional<std::string> result(std::nullopt);
            std::string_view value;
            if (getItem(index, &config) && config->getString(value))
            {
                result = std::string(value);
            }
            return result;
        }

        std::optional<bool> getBool(size_t index) const
        {
            const LdpConfig *config(nullptr);
            std::optional<bool> result(std::nullopt);
            bool value;
            if (getItem(index, &config) && config->getBool(value))
            {
                result = value;
            }
            return result;
        }

        std::optional<Array> getArray(size_t index) const
        {
            const LdpConfig *config(nullptr);
            Array value;
            if (getItem(index, &config) && config->getArray(value))
            {
                return value;
            }
            return std::nullopt;
        }
        
        std::optional<Object> getObject(size_t index) const
        {
            const LdpConfig *config(nullptr);
            Object value;
            if (getItem(index, &config) && config->getObject(value))
            {
                return value;
            }
            return std::nullopt;
        }
        size_t size() const
        {
            return _array.size();
        }

        bool getItem(size_t index, const LdpConfig **value) const
        {
            bool result(false);
            if (index < _array.size())
            {
                *value = _array[index];
                result = true;
            }
            return result;
        }

    private:
        const Array &_array;
    };
};

#endif