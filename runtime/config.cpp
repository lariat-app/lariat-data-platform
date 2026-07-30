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

#include <runtime.hpp>

bool ldprt::Config::parse(const std::string &path)
{
    bool result(false);
    yyjson_read_err err;
    std::unique_ptr<yyjson_doc, decltype(&yyjson_doc_free)> doc(yyjson_read_file(path.c_str(), 0, NULL, &err), &yyjson_doc_free);
    if (doc)
    {
        yyjson_val *root = yyjson_doc_get_root(doc.get());
        result = parseValue(root);
    }
    else
    {
        std::cerr << "ldpx: Failed to parse config file: " << path.c_str() << ", error: " << err.msg << ", position: " << err.pos << std::endl;
    }
    return result;
}

LdpConfigType ldprt::Config::getType() const
{
    return _type;
}

bool ldprt::Config::getInt(int &value) const
{
    if (_type == LdpConfigType::Integer)
    {
        value = std::get<int>(_value);
        return true;
    }
    return false;
}

bool ldprt::Config::getFloat(float &value) const
{
    if (_type == LdpConfigType::Float)
    {
        value = std::get<float>(_value);
        return true;
    }
    return false;
}

bool ldprt::Config::getString(std::string_view &value) const
{
    if (_type == LdpConfigType::String)
    {
        value = std::get<std::string>(_value);
        return true;
    }
    return false;
}

bool ldprt::Config::getBool(bool &value) const
{
    if (_type == LdpConfigType::Boolean)
    {
        value = std::get<bool>(_value);
        return true;
    }
    return false;
}

bool ldprt::Config::getArrayItems(const ArrayItemCallback &callback) const
{
    if (_type == LdpConfigType::Array)
    {
        const ArrayValue &array = std::get<ArrayValue>(_value);
        for (const auto &item : array)
        {
            callback(item.get());
        }
        return true;
    }
    return false;
}

bool ldprt::Config::getObjectItems(const ObjectItemCallback &callback) const
{
    if (_type == LdpConfigType::Object)
    {
        const ObjectValue &object = std::get<ObjectValue>(_value);
        for (const auto &pair : object)
        {
            callback(pair.first, pair.second.get());
        }
        return true;
    }
    return false;
}

bool ldprt::Config::parseValue(yyjson_val *val)
{
    bool result(true);
    if (val)
    {
        yyjson_type type = yyjson_get_type(val);
        switch (type)
        {
        case YYJSON_TYPE_NULL:
            _type = LdpConfigType::Null;
            break;
        case YYJSON_TYPE_BOOL:
            _type = LdpConfigType::Boolean;
            _value = static_cast<bool>(yyjson_get_bool(val));
            break;
        case YYJSON_TYPE_NUM:
            if (yyjson_is_int(val))
            {
                _type = LdpConfigType::Integer;
                _value = static_cast<int>(yyjson_get_int(val));
            }
            else if (yyjson_is_real(val))
            {
                _type = LdpConfigType::Float;
                _value = static_cast<float>(yyjson_get_real(val));
            }
            else
            {
                std::cerr << "ldpx: Unsupported number type in config" << std::endl;
                result = false;
            }
            break;
        case YYJSON_TYPE_STR:
            _type = LdpConfigType::String;
            _value = std::string(yyjson_get_str(val), yyjson_get_len(val));
            break;
        case YYJSON_TYPE_ARR:
            result = parseArray(val);
            break;
        case YYJSON_TYPE_OBJ:
            result = parseObject(val);
            break;
        }
    }
    return result;
}

bool ldprt::Config::parseArray(yyjson_val *val)
{
    _type = LdpConfigType::Array;
    ArrayValue array;
    yyjson_arr_iter iter;
    yyjson_val *item;
    yyjson_arr_iter_init(val, &iter);
    while ((item = yyjson_arr_iter_next(&iter)))
    {
        auto configItem = std::make_unique<Config>();
        if (configItem->parseValue(item))
        {
            array.push_back(std::move(configItem));
        }
        else
        {
            std::cerr << "ldpx: Failed to parse array item in config" << std::endl;
            return false;
        }
    }
    _value = std::move(array);
    return true;
}

bool ldprt::Config::parseObject(yyjson_val *val)
{
    _type = LdpConfigType::Object;
    ObjectValue object;
    yyjson_obj_iter iter;
    yyjson_val *key, *value;
    yyjson_obj_iter_init(val, &iter);
    while ((key = yyjson_obj_iter_next(&iter)))
    {
        value = yyjson_obj_iter_get_val(key);
        const char *keyStr = yyjson_get_str(key);
        auto configValue = std::make_unique<Config>();
        if (configValue->parseValue(value))
        {
            object.emplace(keyStr, std::move(configValue));
        }
        else
        {
            std::cerr << "ldpx: Failed to parse object item in config for key: " << keyStr << std::endl;
            return false;
        }
    }
    _value = std::move(object);
    return true;
}