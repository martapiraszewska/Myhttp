#pragma once
#include <vector>

#include "Response.h"

namespace myhttp {

class ResponseWriter {
public:
    ResponseWriter() = default;
    static std::vector<char> write(const Response& response) noexcept;
};

}  // namespace myhttp