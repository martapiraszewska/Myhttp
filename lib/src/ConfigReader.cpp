#include "myhttp/ConfigReader.h"

#include <toml++/toml.hpp>

#include <spdlog/spdlog.h>

namespace myhttp {

Config ConfigReader::readConfig(std::string_view path){
    toml::table tbl;
    try {
        tbl = toml::parse_file(path);
        this->tbl_ = tbl;

        return this->fillConfigStruct();
    } catch (const toml::parse_error& err) {
        spdlog::error("ConfigReader: Failed to parse config file '{}': {}",
                      path, err.what());
        throw std::runtime_error(std::string("Parsing failed: ") + err.what());
    }
}

Config ConfigReader::readConfigFromTable(const toml::table& tbl){
    this->tbl_ = tbl;
    return this->fillConfigStruct();
}

Config ConfigReader::fillConfigStruct() {
    Config config;

    config.port = this->readInteger("server", "port", std::nullopt);
    config.max_request_size = this->readInteger(
        "http", "max_request_size", DEFAULT_MAX_REQUEST_SIZE);
    config.max_header_size = this->readInteger("http", "max_header_size",
                                               DEFAULT_MAX_HEADER_SIZE);

    auto* hosts = this->tbl_["hosts"].as_table();
    if (hosts) {
        for (const auto& [host_name, host_node] : *hosts) {
            auto directory = host_node.value<std::string>();
            if (!directory) {
                spdlog::error("ConfigReader: Host '{}' has invalid directory",
                              host_name.str());
                throw std::runtime_error(
                    "Directory name is missing or not a string");
            }
            config.hosts[std::string(host_name)] = *directory;
        }
    }

    auto* clients = this->tbl_["clients"].as_table();
    if (clients) {
        for (const auto& [client_name, client_node] : *clients) {
            auto* client_tbl = client_node.as_table();
            if (!client_tbl) {
                continue;
            }
            ClientConfig client_config =
                ConfigReader::fillClientConfigStruct(*client_tbl);
            config.clients[std::string(client_name)] = client_config;
        }
    }
    return config;
}

int ConfigReader::readInteger(std::string_view section_name,
                              std::string_view name,
                              const std::optional<int> default_value) {
    auto node = this->tbl_[section_name][name];
    if (!node) {
        if (!default_value) {
            spdlog::error(
                "ConfigReader: Missing integer value '{}' in section '{}'",
                name, section_name);
            throw std::runtime_error(fmt::format(
                "Missing integer value '{}' in section '{}'",
                name, section_name
            ));
        }
        return *default_value;
    }

    auto value = this->tbl_[section_name][name].value<int>();
    if (!value) {
        spdlog::error(
            "ConfigReader: Invalid integer value '{}' in section '{}'", name,
            section_name);
        throw std::runtime_error(fmt::format(
            "Missing integer value '{}' in section '{}' section_name",
            *value, section_name
        ));
    }
    return *value;
}

ClientConfig ConfigReader::fillClientConfigStruct(
    const toml::table& client_tbl) {
    auto directory = client_tbl["directory"].value<std::string>();
    if (!directory) {
        spdlog::error("ConfigReader: Client config is missing directory");
        throw std::runtime_error("Directory name is missing or not a string");
    }

    auto auth = client_tbl["auth"].value<std::string>();
    if (!auth) {
        spdlog::error("ConfigReader: Client config is missing auth method");
        throw std::runtime_error(
            "Authorization method is missing or not a string");
    }

    ClientConfig client_config;
    client_config.directory = *directory;
    client_config.auth = *auth;

    if (*auth == "Basic") {
        auto password = client_tbl["password"].value<std::string>();
        if (!password) {
            spdlog::error(
                "ConfigReader: Client password is missing or not a string");
            throw std::runtime_error(
                "Client password is missing or not a string");
        }
        client_config.password = *password;
    }

    if (*auth == "Bearer") {
        auto token = client_tbl["token"].value<std::string>();
        if (!token) {
            spdlog::error(
                "ConfigReader: Client token is missing or not a string");
            throw std::runtime_error("Client token is missing or not a string");
        }
        client_config.token = *token;
    }
    return client_config;
}

}  // namespace myhttp
