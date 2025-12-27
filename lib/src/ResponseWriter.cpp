#include "myhttp/ResponseWriter.h"

#include <cstring>
#include <sstream>

std::vector<std::byte> ResponseWriter::write(const myhttp::Response& response) {
    std::ostringstream response_stream;
    response_stream << "HTTP/1.1 " << static_cast<int>(response.status) << " "
                    << myhttp::parseStatusCode(response.status) << "\r\n";

    for (const auto& header : response.headers) {
        response_stream << header.first << ": " << header.second << "\r\n";
    }
    response_stream << "\r\n" << response.body;

    std::string response_text = response_stream.str();

    std::vector<std::byte> raw_response(response_text.size());
    std::memcpy(raw_response.data(), response_text.data(),
                response_text.size());

    return raw_response;
}
