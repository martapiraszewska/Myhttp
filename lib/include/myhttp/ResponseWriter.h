#pragma once
#include <vector>

#include "Response.h"

class ResponseWriter {
public:
    ResponseWriter() = default;
    static std::vector<std::byte> write(const myhttp::Response& response);
};