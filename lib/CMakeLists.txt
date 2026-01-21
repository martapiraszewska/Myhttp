include(FetchContent)

FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG v3.4.0
)
FetchContent_MakeAvailable(tomlplusplus)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

find_package(OpenSSL REQUIRED)

add_library(myhttplib STATIC
    src/Test.cpp
    src/ConfigReader.cpp
    src/RequestReader.cpp
    src/ResponseWriter.cpp
    src/Authenticator.cpp
)

target_link_libraries(myhttplib
    PUBLIC
        tomlplusplus::tomlplusplus
        spdlog::spdlog
        nlohmann_json::nlohmann_json
        OpenSSL::Crypto
)

target_include_directories(myhttplib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include/
)

