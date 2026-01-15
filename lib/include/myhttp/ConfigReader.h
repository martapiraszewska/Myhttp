#pragma once
#include <string>
#include <toml++/toml.hpp>

#include "Config.h"

namespace myhttp {

class ConfigReader {
public:
    ConfigReader() = default;
    Config readConfig(std::string_view path);
    Config readConfigFromTable(const toml::table& tbl);

private:
    toml::table tbl_;
    Config fillConfigStruct();
    int readInteger(std::string_view section_name, std::string_view name,
                    std::optional<int> default_value);
    static ClientConfig fillClientConfigStruct(
        const toml::table& client_tbl);
};

}  // namespace myhttp