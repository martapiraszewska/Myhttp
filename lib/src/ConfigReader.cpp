#include <iostream>
#include <toml++/toml.hpp>
#include <string>
#include <unordered_map>

int main()
{
    toml::table tbl;
    try {
        tbl = toml::parse_file("../config.toml");
    }
    catch (const toml::parse_error& err) {
        std::cerr << "Parsing failed:\n" << err << "\n";
        return 1;
    }

    struct ClientConfig{
        std::string directory;
        std::string auth; // basic or bearer
        std::string password;
        std::string token;
    };

    struct {
        int port;
        int max_request_size;
        int max_header_size;
        std::unordered_map<std::string, ClientConfig> clients;
        std::unordered_map<std::string, std::string> hosts;
    } Config;

    auto port = tbl["server"]["port"].value<int>();
    Config.port = *port;
    auto max_request_size = tbl["http"]["max_request_size"].value<int>();
    Config.max_request_size = *max_request_size;
    auto max_header_size = tbl["http"]["max_header_size"].value<int>();
    Config.max_header_size = *max_header_size;

    auto* hosts = tbl["hosts"].as_table();
    if (hosts) {
        for (const auto& [host_name, host_node] : *hosts) {
            auto directory = host_node.value<std::string>();
            if (!directory) continue;
            Config.hosts[std::string(host_name)] = *directory;
        }
    }

    auto* clients = tbl["clients"].as_table();
    if (clients) {
        for (const auto& [client_name, client_node] : *clients) {
            const auto* client_tbl = client_node.as_table();
            if (!client_tbl) continue;
            auto directory = (*client_tbl)["directory"].value<std::string>();
            auto auth = (*client_tbl)["auth"].value<std::string>();

            ClientConfig client_config;
            client_config.directory = *directory;
            client_config.auth = *auth;
            if (*auth == "Basic") {
                auto password = (*client_tbl)["password"].value<std::string>();
                client_config.password = *password;
            }
            if (*auth == "Bearer") {
                auto token = (*client_tbl)["token"].value<std::string>();
                client_config.token = *token;
            }
            Config.clients[std::string(client_name)] = client_config;
        }
    }
    std::cout << "port: " << Config.port << ", max request size: " << Config.max_request_size;
    std::cout << ", max header size: " << Config.max_header_size << "\nhosts:\n";
    for (auto i : Config.hosts) 
        std::cout << "name: " << i.first << ", directory: " << i.second << "\n";
    std::cout << "clients:\n";
    for (auto i : Config.clients) {
        std::cout << "name: " << i.first << ", directory: " << i.second.directory;
        std::cout << ", auth: " << i.second.auth << ", password: " << i.second.password;
        std::cout << " token: " << i.second.token << "\n";
    }
    return 0;
}