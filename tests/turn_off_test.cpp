#include "fake_screen.hpp"
#include "turn_off.hpp"

#include <catch2/catch_test_macros.hpp>

namespace {

using vcpilot::MonitorKind;

struct Desk {
    State large{{"LARGE", "", "", "", MonitorKind::external}, {{Setting::brightness, 70}}};
    State small{{"SMALL", "", "", "", MonitorKind::external}, {{Setting::brightness, 60}}};
    State laptop{{"LAPTOP", "", "", "", MonitorKind::built_in}, {{Setting::brightness, 30}}};
    int searches = 0;
    int right_after = 0;  ///< The small monitor answers correctly after this many searches.

    Screens screens() {
        Screens all;
        for (auto* state : {&large, &small, &laptop}) all.push_back(std::make_unique<FakeScreen>(*state));
        return all;
    }
    void turn_off() {
        small.lacks_power = right_after > 0;
        turn_off_all(
            screens(),
            [this]() -> vcpilot::Result<Screens> {
                small.lacks_power = ++searches < right_after;
                return screens();
            },
            [](const std::string&) {});
    }
};

}  // namespace

TEST_CASE("every external monitor is turned off once") {
    Desk desk;
    desk.turn_off();
    CHECK(desk.large.times_off == 1);
    CHECK(desk.small.times_off == 1);
    CHECK(desk.laptop.times_off == 0);
    CHECK(desk.searches == 0);
}

TEST_CASE("a monitor that seemed to lack power control is asked again") {
    Desk desk;
    desk.right_after = 2;
    desk.turn_off();
    CHECK(desk.small.times_off == 1);
    CHECK(desk.large.times_off == 1);  // a dark monitor gets no second command
}

TEST_CASE("a monitor without power control does not hold up the shutdown forever") {
    Desk desk;
    desk.right_after = 100;
    desk.turn_off();
    CHECK(desk.small.times_off == 0);
    CHECK(desk.large.times_off == 1);
    CHECK(desk.searches == 2);
}

TEST_CASE("a monitor that does not answer gets no second command") {
    Desk desk;
    desk.small.broken = true;
    desk.turn_off();
    CHECK(desk.large.times_off == 1);
    CHECK(desk.searches == 0);
}
