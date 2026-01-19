#include "myhttp/Authenticator.h"

namespace myhttp {

Authenticator::Authenticator(const Config& config) {
    this->config_ = config;
}

bool Authenticator::authenticate(const Request& request) {
    std::unordered_map<std::string, std::string> headers;
    auto host_iter = request.headers.find("Host");
    if (host_iter == request.headers.end()) {
        return true;
    }
    std::string host_name = host_iter->second;

    auto iter = this->config_.hosts.find(host_name);
    if (iter == this->config_.hosts.end()) {
        return true;
    }

    Auth auth_config = iter->second.auth;

    if (auth_config.type == "None") {
        return true;
    }

    auto auth_iter = request.headers.find("Authorization");
    if (auth_iter == request.headers.end()) {
        return false;
    }
    std::string auth_data = auth_iter->second;
    if (auth_config.type == "Basic") {
        return this->authenticate_basic(auth_data, auth_config);
    }
    if (auth_config.type == "Bearer") {
        return this->authenticate_bearer(auth_data, auth_config);
    }
    return false;
}

bool Authenticator::authenticate_basic(const std::string& auth_data, const Auth& auth_config) {
    std::string decoded_data = Authenticator::base64_decode(auth_data);

    const auto pos = decoded_data.find(':');
    if (pos == std::string::npos) {
        // incorrect auth data
        return false;
    }

    const std::string username = decoded_data.substr(0, pos);
    const std::string password = decoded_data.substr(pos + 1);

    if (username == auth_config.user && password == auth_config.password) {
        return true;
    }

    return false;
}

bool Authenticator::authenticate_bearer(const std::string& auth_data, const Auth& auth_config) {
    return false;
}

std::string Authenticator::base64_decode(const std::string& input) {
    static const std::string BASE64_CHARS =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    std::vector<int> decode_table(256, -1);
    for (int i = 0; i < 64; i++) {
        decode_table[BASE64_CHARS[i]] = i;
    }

    std::string output;
    uint32_t bit_buffer = 0;
    int bits_in_buffer = 0;

    for (unsigned char c : input) {
        if (decode_table[c] == -1) break;
        bit_buffer = (bit_buffer << 6) + decode_table[c];
        bits_in_buffer += 6;
        if (bits_in_buffer >= 8) {
            bits_in_buffer -= 8;
            output.push_back(char((bit_buffer >> bits_in_buffer) & 0xFF));
        }
    }

    return output;
}

std::string Authenticator::base64_encode(const std::string& input) {
    static const std::string BASE64_CHARS =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    std::string output;
    uint32_t bit_buffer = 0;
    int bits_in_buffer = 0;

    for (unsigned char c : input) {
        bit_buffer = (bit_buffer << 8) | c;
        bits_in_buffer += 8;

        while (bits_in_buffer >= 6) {
            bits_in_buffer -= 6;
            uint8_t index = (bit_buffer >> bits_in_buffer) & 0x3F;
            output.push_back(BASE64_CHARS[index]);
        }
    }

    if (bits_in_buffer > 0) {
        uint8_t index =
            (bit_buffer << (6 - bits_in_buffer)) & 0x3F;
        output.push_back(BASE64_CHARS[index]);
    }

    while (output.size() % 4 != 0) {
        output.push_back('=');
    }

    return output;
}

}   // namespace myhttp
