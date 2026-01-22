#pragma once
#include <vector>

#include "Config.h"
#include "Request.h"

namespace myhttp {

class Authenticator {
public:
    Authenticator(Config const& config);
    bool authenticate(Request const& request) noexcept;
    static std::string base64_encode(std::string_view input) noexcept;
    static std::string base64_decode(std::string_view input) noexcept;
    static std::string generate_jwt(std::string_view secret,
                                    int exp_offset_seconds) noexcept;

private:
    std::unordered_map<std::string, HostConfig> hosts_;
    bool authenticate_basic(std::string_view auth_data,
                            Auth const& auth_config) noexcept;
    bool authenticate_bearer(std::string_view auth_data,
                             Auth const& auth_config) noexcept;
    static std::string base64url_decode(std::string_view input) noexcept;
    static std::string base64url_encode(std::string_view input) noexcept;
    static std::vector<std::string_view> split_jwt(
        std::string_view token) noexcept;
    static std::vector<unsigned char> hmac_sha256(
        std::string_view key, std::string_view data) noexcept;
    static bool validate_jwt(std::string_view decoded_header,
                             std::string_view decoded_payload,
                             JwtConfig const& jwt_config) noexcept;
};

}  // namespace myhttp