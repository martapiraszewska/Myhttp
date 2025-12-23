include(FetchContent)

FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG v3.4.0
)
FetchContent_MakeAvailable(tomlplusplus)

add_library(myhttplib STATIC
    src/Test.cpp
    src/HTTPServer.cpp
)

target_link_libraries(myhttplib
    PRIVATE
        tomlplusplus::tomlplusplus
        spdlog::spdlog
)

target_include_directories(myhttplib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include/
)

