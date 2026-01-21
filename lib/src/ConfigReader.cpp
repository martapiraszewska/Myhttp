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
    } catch (const toml::parse_error& err) {
        spdlog::error("ConfigReader: Failed to parse config file '{}': {}",
                      path, err.what());
        throw std::runtime_error(std::string("Parsing failed: ") + err.what());
    }
}

Config ConfigReader::readConfigFromTable(const toml::table& tbl) {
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

    const auto* hosts_array = this->tbl_["hosts"].as_array();
    if (!hosts_array) {
        throw std::runtime_error("Config error: 'hosts' must be an array");
    }
    for (const auto& host_node : *hosts_array) {
        const auto* host_tbl = host_node.as_table();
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
                               const std::optional<int> default_value) {
    const auto node = this->tbl_[section_name][name];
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

HostConfig ConfigReader::parseHost(const toml::table& host_tbl) {
    HostConfig host_config = {};

    const toml::table* auth_tbl = host_tbl["auth"].as_table();
    if (auth_tbl) {
        Auth auth_config = ConfigReader::parseAuth(*auth_tbl);
        host_config.auth = auth_config;
    } else {
        host_config.auth.type = "None";
    }

    std::vector<Mount> mount_list;
    const toml::array* host_mounts = host_tbl["mounts"].as_array();
    if (!host_mounts) {
        throw std::runtime_error("Host has no mounts");
    }
    for (const auto& mount_node : *host_mounts) {
        const auto* mount_tbl = mount_node.as_table();
        if (!mount_tbl) {
            throw std::runtime_error("Mount entry is not a table");
        }
        Mount mount_config = ConfigReader::parseMount(*mount_tbl);
        mount_list.push_back(mount_config);
    }
    host_config.mounts = mount_list;

    return host_config;
}

Auth ConfigReader::parseAuth(const toml::table& auth_tbl) {
    Auth auth_config = {};

    auth_config.type = auth_tbl["type"].value_or<std::string>("None");

    if (auth_config.type == "Basic") {
        auth_config.user =
            auth_tbl["user"].value_or<std::string>("");
        auth_config.password =
            auth_tbl["password"].value_or<std::string>("");

        if (auth_config.user.empty() || auth_config.password.empty()) {
            throw std::runtime_error("Basic auth requires user and password");
        }
    }

    if (auth_config.type == "Bearer") {
        auth_config.jwt.secret =
            auth_tbl["jwt_secret"].value_or<std::string>("");

        auth_config.jwt.algorithm =
            auth_tbl["jwt_algorithm"].value_or<std::string>("HS256");

        auth_config.jwt.verify_exp =
            auth_tbl["jwt_verify_exp"].value_or<bool>(true);

        if (auth_config.jwt.secret.empty()) {
            throw std::runtime_error("Bearer JWT requires jwt_secret");
        }
    }

    return auth_config;
}

Mount ConfigReader::parseMount(const toml::table& mount_tbl) {
    Mount mount_config = {};

    mount_config.location = mount_tbl["location"].value_or<std::string>("");
    mount_config.root = mount_tbl["root"].value_or<std::string>("");

    if (mount_config.location.empty() || mount_config.root.empty()) {
        throw std::runtime_error("Mount must have non-empty location and root");
    }

    return mount_config;
}
}  // namespace myhttp
