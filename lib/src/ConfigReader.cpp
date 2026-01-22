#include "myhttp/ConfigReader.h"

#include <spdlog/spdlog.h>

#include <toml++/toml.hpp>

namespace myhttp {

Config ConfigReader::readConfig(std::string_view path) {
    toml::table tbl;
    try {
        tbl = toml::parse_file(path);
        this->tbl_ = tbl;

        return this->parseConfig();
    } catch (toml::parse_error const& err) {
        spdlog::error("ConfigReader: Failed to parse config file '{}': {}",
                      path, err.what());
        throw std::runtime_error(std::string("Parsing failed: ") + err.what());
    }
}

Config ConfigReader::readConfigFromTable(toml::table const& tbl) {
    this->tbl_ = tbl;
    return this->parseConfig();
}

Config ConfigReader::parseConfig() {
    Config config;

    config.port = this->parseInteger("server", "port", std::nullopt);
    config.max_request_size = this->parseInteger("http", "max_request_size",
                                                 DEFAULT_MAX_REQUEST_SIZE);
    config.max_header_size =
        this->parseInteger("http", "max_header_size", DEFAULT_MAX_HEADER_SIZE);

    auto const* jwt_tbl = this->tbl_["auth"]["jwt"].as_table();
    if (jwt_tbl) {
        JwtConfig jwt_config = ConfigReader::parseJwtConfig(*jwt_tbl);
        config.jwt_config = jwt_config;
    }

    auto const* hosts_array = this->tbl_["hosts"].as_array();
    if (!hosts_array) {
        throw std::runtime_error("Config error: 'hosts' must be an array");
    }
    for (auto const& host_node : *hosts_array) {
        auto const* host_tbl = host_node.as_table();
        if (!host_tbl) {
            throw std::runtime_error("Host entry is not a table");
        }

        std::string name = (*host_tbl)["host"].value_or<std::string>("");
        if (name.empty()) {
            throw std::runtime_error("Host is missing 'host' field");
        }

        HostConfig host_config = ConfigReader::parseHost(*host_tbl);
        config.hosts.insert({name, host_config});
    }

    return config;
}

int ConfigReader::parseInteger(std::string_view section_name,
                               std::string_view name,
                               std::optional<int> const default_value) {
    auto const node = this->tbl_[section_name][name];
    if (!node) {
        if (!default_value) {
            throw std::runtime_error(
                fmt::format("Missing integer value '{}' in section '{}'", name,
                            section_name));
        }
        return *default_value;
    }

    auto value = this->tbl_[section_name][name].value<int>();
    if (!value) {
        throw std::runtime_error(fmt::format(
            "Invalid integer value '{}' in section '{}'", name, section_name));
    }
    return *value;
}

JwtConfig ConfigReader::parseJwtConfig(toml::table const& jwt_tbl) {
    JwtConfig jwt_config = {};

    jwt_config.secret = jwt_tbl["jwt_secret"].value_or("");
    jwt_config.algorithm = jwt_tbl["jwt_algorithm"].value_or("HS256");
    jwt_config.verify_exp = jwt_tbl["jwt_verify_exp"].value_or(true);

    if (jwt_config.secret.empty()) {
        throw std::runtime_error("Global JWT secret is required");
    }

    return jwt_config;
}

HostConfig ConfigReader::parseHost(toml::table const& host_tbl) {
    HostConfig host_config = {};

    toml::table const* auth_tbl = host_tbl["auth"].as_table();
    if (auth_tbl) {
        Auth auth_config = ConfigReader::parseAuth(*auth_tbl);
        host_config.auth = auth_config;
    } else {
        host_config.auth.type = "None";
    }

    std::vector<Mount> mount_list;
    toml::array const* host_mounts = host_tbl["mounts"].as_array();
    if (!host_mounts) {
        throw std::runtime_error("Host has no mounts");
    }
    for (auto const& mount_node : *host_mounts) {
        auto const* mount_tbl = mount_node.as_table();
        if (!mount_tbl) {
            throw std::runtime_error("Mount entry is not a table");
        }
        Mount mount_config = ConfigReader::parseMount(*mount_tbl);
        mount_list.push_back(mount_config);
    }
    host_config.mounts = mount_list;

    return host_config;
}

Auth ConfigReader::parseAuth(toml::table const& auth_tbl) {
    Auth auth_config = {};

    auth_config.type = auth_tbl["type"].value_or<std::string>("None");

    if (auth_config.type == "Basic") {
        auth_config.user = auth_tbl["user"].value_or<std::string>("");
        auth_config.password = auth_tbl["password"].value_or<std::string>("");

        if (auth_config.user.empty() || auth_config.password.empty()) {
            throw std::runtime_error("Basic auth requires user and password");
        }
    }

    return auth_config;
}

Mount ConfigReader::parseMount(toml::table const& mount_tbl) {
    Mount mount_config = {};

    mount_config.location = mount_tbl["location"].value_or<std::string>("");
    mount_config.root = mount_tbl["root"].value_or<std::string>("");

    if (mount_config.location.empty() || mount_config.root.empty()) {
        throw std::runtime_error("Mount must have non-empty location and root");
    }

    return mount_config;
}
}  // namespace myhttp
