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

#ifndef LDPRT_CONFIG_HPP
#define LDPRT_CONFIG_HPP

#include <ldp/framework/config.hpp>
#include <ldp/framework/logger.hpp>

#include <yyjson.h>

#include <istream>
#include <string>
#include <variant>

namespace ldprt
{
    class Config : public LdpConfig
    {
    public:
        Config() = default;
        ~Config() = default;
        bool parse(const std::string &path);
        LdpConfigType getType() const override;
        bool getInt(int &value) const override;
        bool getFloat(float &value) const override;
        bool getString(std::string_view &value) const override;
        bool getBool(bool &value) const override;
        bool getArrayItems(const ArrayItemCallback &callback) const override;
        bool getObjectItems(const ObjectItemCallback &callback) const override;
    private:
        bool parseValue(yyjson_val *val);
        bool parseArray(yyjson_val *val);
        bool parseObject(yyjson_val *val);
        using ArrayValue = std::vector<std::unique_ptr<Config>>;
        using ObjectValue = std::map<std::string, std::unique_ptr<Config>>;
        using Value = std::variant<std::monostate, bool, int, float, std::string, ArrayValue, ObjectValue>;
        LdpConfigType _type{LdpConfigType::Null};
        Value _value;
    };
}

#endif // LDPRT_CONFIG_HPP