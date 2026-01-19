#pragma once
#include <vector>

#include "Request.h"
#include "Config.h"

namespace myhttp {

class Authenticator {
public:
    Authenticator(const Config& config);
    bool authenticate(const Request& request);
    static std::string base64_encode(const std::string& input);
    static std::string base64_decode(const std::string& input);
private:
    Config config_;
    bool authenticate_basic(const std::string& auth_data, const Auth& auth_config);
    bool authenticate_bearer(const std::string& auth_data, const Auth& auth_config);
};

}  // namespace myhttp