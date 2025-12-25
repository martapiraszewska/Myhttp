#include <string>
#include <toml++/toml.hpp>
#include "Config.h"

class ConfigReader {
public:
    ConfigReader() = default;
    myhttp::Config readConfig(const std::string& Path);
    myhttp::Config readConfigFromTable(const toml::table& tbl);
private:
    toml::table tbl;
    myhttp::Config fillConfigStruct();
    int readInteger(const std::string& section_name, const std::string& name, const std::optional<int> default_value);
    myhttp::ClientConfig fillClientConfigStruct(const toml::table& client_tbl);
};