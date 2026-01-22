#pragma once
#include <vector>

#include "Response.h"

namespace myhttp {

class ResponseWriter {
public:
    ResponseWriter() = default;
    static std::vector<char> write(Response const& response) noexcept;
};

}  // namespace myhttp