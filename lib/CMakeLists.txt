include(FetchContent)

FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG v3.4.0
)
FetchContent_MakeAvailable(tomlplusplus)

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
)

target_include_directories(myhttplib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include/
)

