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