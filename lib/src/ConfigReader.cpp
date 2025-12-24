#include <iostream>
#include <toml++/toml.hpp>
#include <string>
#include <unordered_map>
#include "myhttp/ConfigReader.h"

Config ConfigReader::readConfig(std::string Path) {
    toml::table tbl;
    try {
        tbl = toml::parse_file(Path);
        return this->fillConfigStruct(tbl);
    }
    catch (const toml::parse_error& err) {
        throw std::runtime_error(std::string("Parsing failed: ") + err.what());
    }
}

Config ConfigReader::fillConfigStruct(toml::table tbl) {
    Config config;
    config.port = this->readInteger(tbl, "server", "port");
    config.max_request_size = this->readInteger(tbl, "http", "max_request_size");
    config.max_header_size = this->readInteger(tbl, "http", "max_header_size");;

    auto* hosts = tbl["hosts"].as_table();
    if (hosts) {
        for (const auto& [host_name, host_node] : *hosts) {
            auto directory = host_node.value<std::string>();
            if (!directory){
                throw std::runtime_error("Directory name is missing or not a string");
            }
            config.hosts[std::string(host_name)] = *directory;
        }
    }

    auto* clients = tbl["clients"].as_table();
    if (clients) {
        for (const auto& [client_name, client_node] : *clients) {
            auto* client_tbl = client_node.as_table();
            if (!client_tbl) continue;
            ClientConfig client_config = this->fillClientConfigStruct(client_tbl);
            config.clients[std::string(client_name)] = client_config;
        }
    }
    return config;
}

int ConfigReader::readInteger(toml::table tbl, std::string section_name, std::string name) {
    auto value = tbl[section_name][name].value<int>();
    if (!value) {
        throw std::runtime_error(name + "is missing or not an integer");
    }
    return *value;
}

ClientConfig ConfigReader::fillClientConfigStruct(toml::table* client_tbl) {
    auto directory = (*client_tbl)["directory"].value<std::string>();
    if (!directory){
        throw std::runtime_error("Directory name is missing or not a string");
    }

    auto auth = (*client_tbl)["auth"].value<std::string>();
    if (!auth) {
        throw std::runtime_error("Authorization method is missing or not a string");
    }

    ClientConfig client_config;
    client_config.directory = *directory;
    client_config.auth = *auth;

    if (*auth == "Basic") {
        auto password = (*client_tbl)["password"].value<std::string>();
        if (!password) {
            throw std::runtime_error("Client password is missing or not a string");
        }
        client_config.password = *password;
    }

    if (*auth == "Bearer") {
        auto token = (*client_tbl)["token"].value<std::string>();
        if (!token) {
            throw std::runtime_error("Client token is missing or not a string");
        }
        client_config.token = *token;
    }
    return client_config;
}


int main()
{
    ConfigReader configReader = ConfigReader();
    Config config = configReader.readConfig("../config.toml");
    std::cout << "port: " << config.port << ", max request size: " << config.max_request_size;
    std::cout << ", max header size: " << config.max_header_size << "\nhosts:\n";
    for (auto i : config.hosts) 
        std::cout << "name: " << i.first << ", directory: " << i.second << "\n";
    std::cout << "clients:\n";
    for (auto i : config.clients) {
        std::cout << "name: " << i.first << ", directory: " << i.second.directory;
        std::cout << ", auth: " << i.second.auth << ", password: " << i.second.password;
        std::cout << " token: " << i.second.token << "\n";
    }
    return 0;
}