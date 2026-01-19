#include "myhttp/ResponseWriter.h"

#include <cstring>
#include <sstream>

namespace myhttp {

std::vector<char> ResponseWriter::write(const Response& response) noexcept {
    std::ostringstream response_stream;
    response_stream << "HTTP/1.1 " << static_cast<int>(response.status) << " "
                    << parseStatusCode(response.status) << "\r\n";

    for (const auto& header : response.headers) {
        response_stream << header.first << ": " << header.second << "\r\n";
    }
    response_stream << "\r\n" << response.body;

    std::string response_text = response_stream.str();

    std::vector<char> raw_response(response_text.begin(), response_text.end());

    return raw_response;
}

}  // namespace myhttp
