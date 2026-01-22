#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <unordered_map>
#include <vector>

#include "myhttp/Config.h"
#include "myhttp/Response.h"
#include "myhttp/Router.h"

namespace fs = std::filesystem;

TEST_CASE("Simplest routing scenario", "[Router]") {
    std::unordered_map<std::string, std::vector<myhttp::Mount>> const
        host_to_mounts{{"host1",
                        {{.location = "/loc1/", .root = "/root1/"},
                         {.location = "/loc2/", .root = "/root2/"}}}};

    myhttp::Router const router(host_to_mounts);

    SECTION("Routing correct") {
        auto const route_res =
            router.route({.host = "host1", .request_path = "/loc1/123"})
                .value();
        REQUIRE(route_res.root == "/root1/");
        REQUIRE(route_res.resourcePath == "123");
        REQUIRE(route_res.childrenMounts.empty());
    }

    SECTION("Host not found") {
        auto const route_res =
            router.route({.host = "host2", .request_path = "/loc1/"}).error();
        REQUIRE(route_res.status == myhttp::HttpStatusCode::NOT_FOUND);
    }

    SECTION("No path matches") {
        auto const route_res =
            router.route({.host = "host1", .request_path = "/loc1"}).error();
        REQUIRE(route_res.status == myhttp::HttpStatusCode::NOT_FOUND);
    }
}

TEST_CASE("Children mounts", "[Router]") {
    std::unordered_map<std::string, std::vector<myhttp::Mount>> const
        host_to_mounts{{"host1",
                        {{.location = "/loc1/", .root = "/root1/"},
                         {.location = "/loc1/child_mount1/", .root = "/root2/"},
                         {.location = "/loc1/child_mount2/", .root = "/root3/"},
                         {.location = "/loc1/child.txt", .root = "/root3/"}}}};

    myhttp::Router const router(host_to_mounts);

    SECTION("Routing correct") {
        auto const route_res =
            router.route({.host = "host1", .request_path = "/loc1/"}).value();

        REQUIRE(route_res.root == "/root1/");
        REQUIRE(route_res.resourcePath == "");
        REQUIRE(route_res.childrenMounts ==
                std::vector<std::string>{"child_mount1/", "child_mount2/",
                                         "child.txt"});
    }
}
