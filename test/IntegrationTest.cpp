#include <httplib.h>

#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <string>
#include <thread>
#include <unordered_map>

#include "TempDir.h"
#include "myhttp/HTTPServer.hpp"

// Template integration test - currently not working until router is integrated
TEST_CASE("Server GET request", "Integration") {
    TempDir temp_dir;
    std::ofstream(temp_dir.path() / "test.txt") << "1234";

    std::unordered_map<std::string, std::vector<myhttp::Mount>> const
        host_to_mounts{
            {"localhost", {{.location = "/", .root = temp_dir.path()}}}};

    myhttp::Router router(std::move(host_to_mounts));

    myhttp::HTTPServer server(std::move(router));

    std::atomic_bool server_ready = false;

    // Run server in background lambda thread
    std::thread server_thread([&server, &server_ready]() {
        server_ready = true;
        REQUIRE_NOTHROW(server.listenAndServe("127.0.0.1", "8000"));
    });

    // Wait for server to start
    while (!server_ready)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // HTTP
    httplib::Client cli("127.0.0.1", 8000);

    httplib::Headers headers{{"Host", "localhost"}};

    if (auto res = cli.Get("/test.txt", headers)) {
        REQUIRE(res->status == httplib::StatusCode::OK_200);
        REQUIRE(res->body == "1234\n");
        server.requestStop();
        cli.Get("/");
    }
    server.requestStop();
    server_thread.join();
}