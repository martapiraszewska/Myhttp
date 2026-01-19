#pragma once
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
    Config parseConfig();
    int parseInteger(std::string_view section_name, std::string_view name,
                     std::optional<int> default_value);
    static HostConfig parseHost(const toml::table& host_tbl);
    static Auth parseAuth(const toml::table& auth_tbl);
    static Mount parseMount(const toml::table& mount_tbl);
};

}  // namespace myhttp