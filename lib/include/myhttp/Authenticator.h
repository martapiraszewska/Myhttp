#pragma once
#include <vector>

#include "Request.h"
#include "Config.h"

namespace myhttp {

class Authenticator {
public:
    Authenticator(const Config& config);
    bool authenticate(const Request& request);
private:
    Config config_;
    bool authenticate_basic(const std::string& auth_data, const Auth& auth_config);
    bool authenticate_bearer(const std::string& auth_data, const Auth& auth_config);
};

}  // namespace myhttp