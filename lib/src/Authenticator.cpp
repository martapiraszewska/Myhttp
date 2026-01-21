#include "myhttp/Authenticator.h"
#include <ctime>
#include <openssl/hmac.h>
#include <openssl/evp.h>
#include <nlohmann/json.hpp>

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
    JwtConfig jwt_config = auth_config.jwt;

    std::vector<std::string> token_parts = Authenticator::split_jwt(auth_data);

    if (token_parts.size() != 3) {
        return false;
    }

    const std::string& encoded_header = token_parts[0];
    const std::string& encoded_payload = token_parts[1];
    const std::string& encoded_signature = token_parts[2];

    std::string decoded_header = base64url_decode(encoded_header);
    std::string decoded_payload = base64url_decode(encoded_payload);
    std::string decoded_sig_str = base64url_decode(encoded_signature);
    std::vector<unsigned char> decoded_signature(
        decoded_sig_str.begin(), decoded_sig_str.end()
    );
    try {
        nlohmann::json header = nlohmann::json::parse(decoded_header);

        if (header.value("alg", "") != "HS256" || jwt_config.algorithm != "HS256")
            return false;

        if (header.value("typ", "") != "JWT")
            return false;

        if (jwt_config.verify_exp) {
            nlohmann::json json_payload = nlohmann::json::parse(decoded_payload);
            int exp_time = json_payload.value("exp", 0); 

            if (exp_time < std::time(nullptr)) {
                return false;
            }
        }
    } catch (const nlohmann::json::exception&) {
        return false;
    }

    std::string signing_input = encoded_header + '.' + encoded_payload;
    auto expected_signature = hmac_sha256(jwt_config.secret, signing_input); 

    if (decoded_signature != expected_signature) {
        return false;
    }
    
    return true;
    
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

std::string Authenticator::base64url_decode(std::string input) {
    for (char& c : input) {
        if (c == '-') {
           c = '+'; 
        }
        else if (c == '_') {
           c = '/'; 
        }
    }

    while (input.size() % 4 != 0) {
        input.push_back('=');
    }

    input = Authenticator::base64_decode(input);
    return input;
}

std::string Authenticator::base64url_encode(const std::string& input) {
    std::string b64 = Authenticator::base64_encode(input);

    for (char& c : b64) {
        if (c == '+') {
            c = '-';
        }
        else if (c == '/') {
            c = '_';
        }
    }

    while (!b64.empty() && b64.back() == '=') {
        b64.pop_back();
    }

    return b64;
}

std::vector<std::string> Authenticator::split_jwt(const std::string& token) {
    std::vector<std::string> token_parts;
    size_t start = 0;
    size_t end;

    while ((end = token.find('.', start)) != std::string::npos) {
        token_parts.push_back(token.substr(start, end - start));
        start = end + 1;
    }
    token_parts.push_back(token.substr(start));
    return token_parts;
}

std::vector<unsigned char> Authenticator::hmac_sha256(
    const std::string &secret_key,
    const std::string &data)
{
    unsigned char* result;
    unsigned int len = EVP_MAX_MD_SIZE;

    result = HMAC(
        EVP_sha256(),
        secret_key.data(), secret_key.size(),
        reinterpret_cast<const unsigned char*>(data.data()), data.size(),
        nullptr, &len
    );

    return std::vector<unsigned char>(result, result + len);
}

std::string Authenticator::generate_jwt(const std::string& secret, int exp_offset_seconds) {
    std::string header = R"({"alg": "HS256","typ": "JWT"})";
    std::string encoded_header = Authenticator::base64url_encode(header);

    long exp_time = std::time(nullptr) + exp_offset_seconds;
    std::string payload = "{\"exp\": " + std::to_string(exp_time) + "}";
    std::string encoded_payload = Authenticator::base64url_encode(payload);

    std::string signing_input = encoded_header + "." + encoded_payload;
    std::vector<unsigned char> signature_bytes_vec = Authenticator::hmac_sha256(secret, signing_input);
    std::string signature_bytes(signature_bytes_vec.begin(), signature_bytes_vec.end());
    std::string encoded_signature = Authenticator::base64url_encode(signature_bytes);

    return encoded_header + "." + encoded_payload + "." + encoded_signature;
}


}   // namespace myhttp
