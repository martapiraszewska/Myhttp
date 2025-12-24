#include <string>
#include "Config.h"

class ConfigReader {
public:
    ConfigReader() = default;
    Config readConfig(std::string Path);
private:
};