include(FetchContent)

FetchContent_Declare(
   catch2
   GIT_REPOSITORY https://github.com/catchorg/Catch2
   GIT_TAG v3.11.0
)
FetchContent_MakeAvailable(catch2)

FetchContent_Declare(
   cpp-httplib
   GIT_REPOSITORY https://github.com/yhirose/cpp-httplib
   GIT_TAG v0.28.0
)
FetchContent_MakeAvailable(cpp-httplib)

add_executable(myhttplib-test
    Test.cpp
    TestRouter.cpp
)

target_link_libraries(myhttplib-test
    PRIVATE
        myhttplib
        Catch2::Catch2WithMain
)

target_include_directories(myhttplib-test
    PRIVATE
        ${CMAKE_SOURCE_DIR}/lib/src
        ${CMAKE_SOURCE_DIR}/lib/include
)

add_executable(myhttplib-integration-test
    IntegrationTest.cpp
)

target_link_libraries(myhttplib-integration-test
    PRIVATE
        myhttplib
        httplib::httplib
        Catch2::Catch2WithMain
)

target_include_directories(myhttplib-integration-test
    PRIVATE
        ${CMAKE_SOURCE_DIR}/lib/src
        ${CMAKE_SOURCE_DIR}/lib/include
)
