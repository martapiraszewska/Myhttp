#include <string>
#include <toml++/toml.hpp>
#include "Config.h"

class ConfigReader {
public:
    ConfigReader() = default;
    Config readConfig(std::string Path);
private:
    Config fillConfigStruct(toml::table tbl);
    int readInteger(toml::table tbl, std::string section_name, std::string name);
    ClientConfig fillClientConfigStruct(toml::table* client_tbl);
};