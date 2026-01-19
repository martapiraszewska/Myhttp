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
    if (auth_config.type == "Baarer") {
        return this->authenticate_bearer(auth_data, auth_config);
    }
}

bool Authenticator::authenticate_basic(const std::string& auth_data, const Auth& auth_config) {

}

bool Authenticator::authenticate_bearer(const std::string& auth_data, const Auth& auth_config) {
    
}


}   // namespace myhttp
