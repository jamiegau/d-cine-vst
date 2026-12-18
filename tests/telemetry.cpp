// SPDX-License-Identifier: MIT | D-Cine | https://github.com/jamiegau/d-cine-vst
// Compile the private transport here to exercise its envelope without contacting a service.
#include "shared/Telemetry.cpp"
#include "shared/Brand.h"
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::fprintf(stderr, "Check failed at %d\n", __LINE__);                                     \
            return 1;                                                                                   \
        }                                                                                               \
    } while (0)
int main(int argc, char **argv) {
    using namespace dcine::telemetry;
    CHECK(version("0.10.0") > version("0.9.99"));
    for (auto s : {"v1.2.3", "1.2", "1.2.3-dev", "01.2.3", "123456.1.2", "1.2.3\n", "1.2.3.4"})
        CHECK(!version(s));
    dcine::UpgradeNotice icon{456, 24};
    accept(DCINE_VERSION);
    CHECK(!upgrade() && !icon.update(456, 24));
    accept("12.10.9");
    CHECK(icon.update(456, 24) && icon.hovering && icon.latest == version("12.10.9"));
    CHECK(icon.update(0, 0) && !icon.hovering);
    accept("0.0.1");
    CHECK(!upgrade());
    for (auto test : {std::pair<double, const char *>{0, "unknown"},
                      {-1, "unknown"},
                      {15, "ad15"},
                      {20, "ad15"},
                      {30, "ad30"},
                      {60, "ad60"},
                      {180, "trailer"},
                      {240, "trailer"},
                      {300, "short"},
                      {1800, "series"},
                      {3600, "documentary"},
                      {5400, "feature"}})
        CHECK(band(test.first) == std::string(test.second));
    CHECK(duration("header\nDCINE_SECONDS=26.0\t\n") == 26 && !duration("no project"));
    auto body = payload({"upmix", 26}, "15.1");
    CHECK(body == std::string("{\"plugin\":\"upmix\",\"version\":\"" DCINE_VERSION "\",\"os\":\"") +
                      platform + "\",\"os_version\":\"15.1\",\"duration_band\":\"ad30\"}");
#ifndef _WIN32
    CHECK(run("/usr/bin/printf", {"%s", "1.2.3"}, 1000) == "1.2.3");
    if (argc == 2) {
        auto reply = run(interpreter(argv[1]), {"-l", "lua", "-x", query}, 1800);
        CHECK(duration(reply) > 0);
        std::puts(payload({"leqm", duration(reply)}, osVersion()).c_str());
    }
#endif
    return 0;
}
