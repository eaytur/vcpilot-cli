#include "cli.hpp"
#include "fake_screen.hpp"

#include <catch2/catch_test_macros.hpp>

#include <sstream>
#include <utility>

namespace {

using vcpilot::Errc;
using vcpilot::Error;
using vcpilot::MonitorKind;

struct Desk {
    State large{{"SAM-76E3-A1", "SAM", "LS27DG30X", "A1", MonitorKind::external},
                {{Setting::brightness, 70}, {Setting::contrast, 50}, {Setting::volume, 20}}};
    State small{{"SAM-71D9-B2", "SAM", "LS24AG32x", "B2", MonitorKind::external},
                {{Setting::brightness, 60}, {Setting::contrast, 40}}};
    State laptop{{"CMN-175C", "CMN", "", "", MonitorKind::built_in}, {{Setting::brightness, 30}}};

    bool searched = false;
    std::ostringstream out;
    std::ostringstream err;

    int operator()(std::vector<std::string_view> args) {
        return run(args, [this] { return screens(); }, out, err);
    }
    vcpilot::Result<Screens> screens() {
        searched = true;
        Screens all;
        for (auto* state : {&large, &small, &laptop}) all.push_back(std::make_unique<FakeScreen>(*state));
        return all;
    }
};

}  // namespace

TEST_CASE("list shows every monitor") {
    Desk desk;
    CHECK(desk({"list"}) == exit_code::success);
    CHECK(desk.out.str() ==
          "SAM-76E3-A1  LS27DG30X\nSAM-71D9-B2  LS24AG32x\nCMN-175C  (laptop screen)\n");
}

TEST_CASE("get reads every monitor that has the setting") {
    Desk desk;
    CHECK(desk({"get", "contrast"}) == exit_code::success);
    CHECK(desk.out.str() == "SAM-76E3-A1  LS27DG30X  50%\nSAM-71D9-B2  LS24AG32x  40%\n");
    CHECK(desk.err.str().empty());
}

TEST_CASE("set changes every monitor, or only the chosen one") {
    Desk desk;
    SECTION("all") {
        CHECK(desk({"set", "brightness", "0"}) == exit_code::success);
        CHECK(desk.large.values[Setting::brightness] == 0);
        CHECK(desk.small.values[Setting::brightness] == 0);
        CHECK(desk.laptop.values[Setting::brightness] == 0);
    }
    SECTION("by part of the model, in any case") {
        CHECK(desk({"set", "brightness", "100", "--monitor", "ls27"}) == exit_code::success);
        CHECK(desk.large.values[Setting::brightness] == 100);
        CHECK(desk.small.values[Setting::brightness] == 60);
    }
    SECTION("by ID, with the option first") {
        CHECK(desk({"--monitor", "SAM-71D9-B2", "set", "brightness", "5"}) == exit_code::success);
        CHECK(desk.small.values[Setting::brightness] == 5);
        CHECK(desk.large.values[Setting::brightness] == 70);
    }
}

TEST_CASE("off turns off only the chosen monitor") {
    Desk desk;
    CHECK(desk({"off", "--monitor", "LS24"}) == exit_code::success);
    CHECK(desk.small.times_off == 1);
    CHECK(desk.large.times_off == 0);
    CHECK(desk({"off", "--monitor", "sam"}) == exit_code::failure);
    CHECK(desk.large.times_off == 0);
    desk.large.broken = true;
    CHECK(desk({"off", "--monitor", "LS27"}) == exit_code::failure);
}

TEST_CASE("an exact ID wins over a longer ID that contains it") {
    Desk desk;
    desk.large.info.id = "SAM-71D9-B2-LONGER";
    CHECK(desk({"set", "brightness", "5", "--monitor", "SAM-71D9-B2"}) == exit_code::success);
    CHECK(desk.small.values[Setting::brightness] == 5);
    CHECK(desk.large.values[Setting::brightness] == 70);
}

TEST_CASE("an unclear monitor name changes nothing") {
    Desk desk;
    CHECK(desk({"set", "brightness", "5", "--monitor", "sam"}) == exit_code::failure);
    CHECK(desk({"set", "brightness", "5", "--monitor", "dell"}) == exit_code::failure);
    CHECK(desk.large.values[Setting::brightness] == 70);
    CHECK(desk.small.values[Setting::brightness] == 60);
}

TEST_CASE("one failing monitor does not stop the others") {
    Desk desk;
    desk.large.broken = true;
    CHECK(desk({"set", "brightness", "5"}) == exit_code::failure);
    CHECK(desk.small.values[Setting::brightness] == 5);
    CHECK(desk.err.str() == "SAM-76E3-A1  LS27DG30X  failed: no answer\n");
}

TEST_CASE("a setting that the chosen monitor lacks is an error") {
    Desk desk;
    CHECK(desk({"get", "volume", "--monitor", "CMN"}) == exit_code::failure);
    CHECK(desk.err.str() == "vcpilot: this monitor does not support this setting\n");
}

TEST_CASE("a wrong command line never reaches a monitor") {
    const std::vector<std::vector<std::string_view>> wrong{
        {}, {"dim"}, {"list", "all"}, {"list", "--monitor", "x"}, {"get"}, {"get", "power"},
        {"set", "power", "0"}, {"set", "brightness"}, {"set", "brightness", "101"},
        {"set", "brightness", "-1"}, {"set", "brightness", "5%"}, {"set", "brightness", ""},
        {"set", "brightness", "5", "6"}, {"get", "volume", "--monitor"},
        {"get", "volume", "--monitor", ""}, {"get", "volume", "--all"},
        {"off"}, {"off", "LS27"}, {"off", "all", "--monitor", "LS27"}};
    for (const auto& args : wrong) {
        Desk desk;
        CHECK(desk(args) == exit_code::usage);
        CHECK_FALSE(desk.searched);
        CHECK_FALSE(desk.err.str().empty());
    }
}

TEST_CASE("help needs no monitors") {
    for (const auto* word : {"help", "--help", "-h"}) {
        Desk desk;
        CHECK(desk({word}) == exit_code::success);
        CHECK_FALSE(desk.searched);
        CHECK(desk.out.str().contains("vcpilot set"));
    }
}

TEST_CASE("failing to find monitors is an error") {
    std::ostringstream out, err;
    CHECK(run({"list"}, [] { return Screens{}; }, out, err) == exit_code::failure);
    CHECK(run({"list"},
              []() -> vcpilot::Result<Screens> {
                  return std::unexpected(Error{Errc::system_failure, {}, "broken"});
              },
              out, err) == exit_code::failure);
    CHECK(err.str() == "vcpilot: no monitors found\nvcpilot: broken\n");
}
