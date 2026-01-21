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
    static std::string generate_jwt(const std::string& secret, int exp_offset_seconds);
private:
    Config config_;
    bool authenticate_basic(const std::string& auth_data, const Auth& auth_config);
    bool authenticate_bearer(const std::string& auth_data, const Auth& auth_config);
    static std::string base64url_decode(std::string input);
    static std::string base64url_encode(const std::string& input);
    static std::vector<std::string> split_jwt(const std::string& token);
    static std::vector<unsigned char> hmac_sha256(const std::string &key, const std::string &data);
};

}  // namespace myhttp