#include "myhttp/ConfigReader.h"

#include <iostream>
#include <string>
#include <toml++/toml.hpp>

myhttp::Config ConfigReader::readConfig(const std::string& path) {
    toml::table tbl;
    try {
        tbl = toml::parse_file(path);
        this->tbl = tbl;
        return this->fillConfigStruct();
    } catch (const toml::parse_error& err) {
        throw std::runtime_error(std::string("Parsing failed: ") + err.what());
    }
}

myhttp::Config ConfigReader::readConfigFromTable(const toml::table& tbl) {
    this->tbl = tbl;
    return this->fillConfigStruct();
}

myhttp::Config ConfigReader::fillConfigStruct() {
    myhttp::Config config;
    config.port = this->readInteger("server", "port", std::nullopt);
    config.max_request_size = this->readInteger(
        "http", "max_request_size", myhttp::DEFAULT_MAX_REQUEST_SIZE);
    config.max_header_size = this->readInteger("http", "max_header_size",
                                               myhttp::DEFAULT_MAX_HEADER_SIZE);

    auto* hosts = this->tbl["hosts"].as_table();
    if (hosts) {
        for (const auto& [host_name, host_node] : *hosts) {
            auto directory = host_node.value<std::string>();
            if (!directory) {
                throw std::runtime_error(
                    "Directory name is missing or not a string");
            }
            config.hosts[std::string(host_name)] = *directory;
        }
    }

    auto* clients = this->tbl["clients"].as_table();
    if (clients) {
        for (const auto& [client_name, client_node] : *clients) {
            auto* client_tbl = client_node.as_table();
            if (!client_tbl) {
                continue;
            }
            myhttp::ClientConfig client_config =
                ConfigReader::fillClientConfigStruct(*client_tbl);
            config.clients[std::string(client_name)] = client_config;
        }
    }
    return config;
}

int ConfigReader::readInteger(const std::string& section_name,
                              const std::string& name,
                              const std::optional<int> default_value) {
    auto node = this->tbl[section_name][name];
    if (!node) {
        if (!default_value) {
            throw std::runtime_error(name + " is missing or not an integer");
        }
        return *default_value;
    }
    auto value = this->tbl[section_name][name].value<int>();
    if (!value) {
        throw std::runtime_error(name + " is missing or not an integer");
    }
    return *value;
}

myhttp::ClientConfig ConfigReader::fillClientConfigStruct(
    const toml::table& client_tbl) {
    auto directory = client_tbl["directory"].value<std::string>();
    if (!directory) {
        throw std::runtime_error("Directory name is missing or not a string");
    }

    auto auth = client_tbl["auth"].value<std::string>();
    if (!auth) {
        throw std::runtime_error(
            "Authorization method is missing or not a string");
    }

    myhttp::ClientConfig client_config;
    client_config.directory = *directory;
    client_config.auth = *auth;

    if (*auth == "Basic") {
        auto password = client_tbl["password"].value<std::string>();
        if (!password) {
            throw std::runtime_error(
                "Client password is missing or not a string");
        }
        client_config.password = *password;
    }

    if (*auth == "Bearer") {
        auto token = client_tbl["token"].value<std::string>();
        if (!token) {
            throw std::runtime_error("Client token is missing or not a string");
        }
        client_config.token = *token;
    }
    return client_config;
}
