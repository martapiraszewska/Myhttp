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
# This is the same library as boost.asio, but since it's header only
# it can be fetched separately
FetchContent_Declare(
    asio
    GIT_REPOSITORY https://github.com/chriskohlhoff/asio
    GIT_TAG asio-1-36-0
)
FetchContent_MakeAvailable(asio)

FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog
    GIT_TAG v1.16.0
)
FetchContent_MakeAvailable(spdlog)


add_library(asio INTERFACE)
target_include_directories(asio INTERFACE ${asio_SOURCE_DIR}/asio/include)
target_compile_definitions(asio INTERFACE ASIO_STANDALONE)

set(THREADS_PREFER_PTHREAD_FLAG TRUE)
find_package(Threads)

add_library(myhttplib STATIC
    src/HTTPServer.cpp
    src/ConfigReader.cpp
    src/RequestReader.cpp
    src/ResponseWriter.cpp
    src/Authenticator.cpp
    src/Handler.cpp
    src/Router.cpp
)

# Asio should probably be private later on.
target_link_libraries(myhttplib
    PRIVATE
        spdlog::spdlog
    PUBLIC
        tomlplusplus::tomlplusplus
        spdlog::spdlog
        nlohmann_json::nlohmann_json
        OpenSSL::Crypto
        asio
        Threads::Threads
)


target_include_directories(myhttplib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include/
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/
)

