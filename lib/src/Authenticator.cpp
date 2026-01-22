#include "myhttp/Authenticator.h"

#include <openssl/evp.h>
#include <openssl/hmac.h>

#include <ctime>
#include <nlohmann/json.hpp>

namespace myhttp {

Authenticator::Authenticator(Config config) : config_(std::move(config)) {}

bool Authenticator::authenticate(Request const& request) const noexcept {
    auto const host_iter = request.headers.find("Host");
    if (host_iter == request.headers.end()) {
        return true;
    }
    std::string const host_name = host_iter->second;

    auto const iter = this->config_.hosts.find(host_name);
    if (iter == this->config_.hosts.end()) {
        return true;
    }

    Auth const auth_config = iter->second.auth;

    if (auth_config.type == "None") {
        return true;
    }

    auto const auth_iter = request.headers.find("Authorization");
    if (auth_iter == request.headers.end()) {
        return false;
    }
    std::string_view auth_data = auth_iter->second;
    if (auth_config.type == "Basic") {
        return Authenticator::authenticate_basic(auth_data, auth_config);
    }
    if (auth_config.type == "Bearer") {
        return Authenticator::authenticate_bearer(auth_data, auth_config);
    }
    return false;
}

bool Authenticator::authenticate_basic(std::string_view auth_data,
                                       Auth const& auth_config) noexcept {
    std::string const decoded_data = Authenticator::base64_decode(auth_data);

    auto const pos = decoded_data.find(':');
    if (pos == std::string::npos) {
        return false;
    }

    std::string const username = decoded_data.substr(0, pos);
    std::string const password = decoded_data.substr(pos + 1);

    return (username == auth_config.user && password == auth_config.password);
}

bool Authenticator::authenticate_bearer(std::string_view auth_data,
                                        Auth const& auth_config) noexcept {
    JwtConfig const jwt_config = auth_config.jwt;

    auto const token_parts = Authenticator::split_jwt(auth_data);

    if (token_parts.size() != 3) {
        return false;
    }

    std::string_view encoded_header = token_parts[0];
    std::string_view encoded_payload = token_parts[1];
    std::string_view encoded_signature = token_parts[2];

    std::string const decoded_header = base64url_decode(encoded_header);
    std::string const decoded_payload = base64url_decode(encoded_payload);
    std::string const decoded_sig_str = base64url_decode(encoded_signature);

    std::vector<unsigned char> const decoded_signature(decoded_sig_str.begin(),
                                                       decoded_sig_str.end());

    if (!Authenticator::validate_jwt(decoded_header, decoded_payload,
                                     jwt_config)) {
        return false;
    }

    std::string const signing_input =
        std::string(encoded_header) + "." + std::string(encoded_payload);
    auto const expected_signature =
        hmac_sha256(jwt_config.secret, signing_input);

    return (decoded_signature == expected_signature);
}

std::string Authenticator::base64_decode(std::string_view input) noexcept {
    static std::string_view base_64_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    static std::array<int, 256> const decode_table = [] {
        std::array<int, 256> table{};
        table.fill(-1);
        for (int i = 0; i < 64; ++i) {
            table[static_cast<unsigned char>(base_64_chars[i])] = i;
        }
        return table;
    }();

    std::string output;
    uint32_t bit_buffer = 0;
    int bits_in_buffer = 0;

    for (unsigned char input_char : input) {
        if (decode_table[input_char] == -1) {
            break;
        }
        bit_buffer = (bit_buffer << 6) + decode_table[input_char];
        bits_in_buffer += 6;
        if (bits_in_buffer >= 8) {
            bits_in_buffer -= 8;
            output.push_back(char((bit_buffer >> bits_in_buffer) & 0xFF));
        }
    }

    return output;
}

std::string Authenticator::base64_encode(std::string_view input) noexcept {
    static std::string_view base_64_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    std::string output;
    uint32_t bit_buffer = 0;
    int bits_in_buffer = 0;

    for (unsigned char input_char : input) {
        bit_buffer = (bit_buffer << 8) | input_char;
        bits_in_buffer += 8;

        while (bits_in_buffer >= 6) {
            bits_in_buffer -= 6;
            uint8_t index = (bit_buffer >> bits_in_buffer) & 0x3F;
            output.push_back(base_64_chars[index]);
        }
    }

    if (bits_in_buffer > 0) {
        uint8_t index = (bit_buffer << (6 - bits_in_buffer)) & 0x3F;
        output.push_back(base_64_chars[index]);
    }

    while (output.size() % 4 != 0) {
        output.push_back('=');
    }

    return output;
}

std::string Authenticator::base64url_decode(std::string_view input) noexcept {
    std::string output(input);
    for (char& input_char : output) {
        if (input_char == '-') {
            input_char = '+';
        } else if (input_char == '_') {
            input_char = '/';
        }
    }

    while (output.size() % 4 != 0) {
        output.push_back('=');
    }

    output = Authenticator::base64_decode(output);
    return output;
}

std::string Authenticator::base64url_encode(std::string_view input) noexcept {
    std::string output = Authenticator::base64_encode(input);

    for (char& input_char : output) {
        if (input_char == '+') {
            input_char = '-';
        } else if (input_char == '/') {
            input_char = '_';
        }
    }

    while (!output.empty() && output.back() == '=') {
        output.pop_back();
    }

    return output;
}

std::vector<std::string_view> Authenticator::split_jwt(
    std::string_view token) noexcept {
    std::vector<std::string_view> token_parts;
    size_t start = 0;

    while (true) {
        size_t dot_pos = token.find('.', start);
        if (dot_pos == std::string_view::npos) {
            token_parts.emplace_back(token.substr(start));
            break;
        }

        token_parts.emplace_back(token.substr(start, dot_pos - start));
        start = dot_pos + 1;
    }

    return token_parts;
}

std::vector<unsigned char> Authenticator::hmac_sha256(
    std::string_view secret_key, std::string_view data) noexcept {
    unsigned int len = EVP_MAX_MD_SIZE;

    unsigned char* result =
        HMAC(EVP_sha256(), secret_key.data(), secret_key.size(),
             reinterpret_cast<unsigned char const*>(data.data()), data.size(),
             nullptr, &len);

    return {std::vector<unsigned char>(result, result + len)};
}

bool Authenticator::validate_jwt(std::string_view decoded_header,
                                 std::string_view decoded_payload,
                                 JwtConfig const& jwt_config) noexcept {
    try {
        nlohmann::json const header = nlohmann::json::parse(decoded_header);

        if (header.value("alg", "") != "HS256" ||
            jwt_config.algorithm != "HS256") {
            return false;
        }

        if (header.value("typ", "") != "JWT") {
            return false;
        }

        if (jwt_config.verify_exp) {
            nlohmann::json const json_payload =
                nlohmann::json::parse(decoded_payload);
            int exp_time = json_payload.value("exp", 0);

            if (exp_time < std::time(nullptr)) {
                return false;
            }
        }
    } catch (nlohmann::json::exception const&) {
        return false;
    }
    return true;
}

std::string Authenticator::generate_jwt(std::string_view secret,
                                        int exp_offset_seconds) noexcept {
    std::string_view header = R"({"alg": "HS256","typ": "JWT"})";
    std::string const encoded_header = Authenticator::base64url_encode(header);

    long const exp_time = std::time(nullptr) + exp_offset_seconds;
    std::string const payload = "{\"exp\": " + std::to_string(exp_time) + "}";
    std::string const encoded_payload =
        Authenticator::base64url_encode(payload);

    std::string const signing_input = encoded_header + "." + encoded_payload;
    std::vector<unsigned char> const signature_bytes_vec =
        Authenticator::hmac_sha256(secret, signing_input);
    std::string const signature_bytes(signature_bytes_vec.begin(),
                                      signature_bytes_vec.end());
    std::string const encoded_signature =
        Authenticator::base64url_encode(signature_bytes);

    return encoded_header + "." + encoded_payload + "." + encoded_signature;
}

}  // namespace myhttp
