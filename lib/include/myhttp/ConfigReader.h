#pragma once
#include <toml++/toml.hpp>

#include "Config.h"

namespace myhttp {

class ConfigReader {
public:
    ConfigReader() = default;
    Config readConfig(std::string_view path);
    Config readConfigFromTable(toml::table const& tbl);

private:
    toml::table tbl_;
    Config parseConfig();
    int parseInteger(std::string_view section_name, std::string_view name,
                     std::optional<int> default_value);
    static JwtConfig parseJwtConfig(toml::table const& jwt_tbl);
    static HostConfig parseHost(toml::table const& host_tbl);
    static Auth parseAuth(toml::table const& auth_tbl);
    static Mount parseMount(toml::table const& mount_tbl);
};

}  // namespace myhttp