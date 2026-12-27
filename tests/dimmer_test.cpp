#include "dimmer.hpp"
#include "fake_screen.hpp"

#include <catch2/catch_test_macros.hpp>

#include <fstream>

namespace {

using vcpilot::MonitorKind;

struct Desk {
    std::filesystem::path file = std::filesystem::temp_directory_path() / "vcpilot-dimmer-test";
    State large{{"LARGE", "", "", "", MonitorKind::external}, {{Setting::brightness, 70}}};
    State small{{"SMALL@5&a&0", "", "", "", MonitorKind::external}, {{Setting::brightness, 60}}};
    State laptop{{"LAPTOP", "", "", "", MonitorKind::built_in}, {{Setting::brightness, 30}}};

    Desk() { std::filesystem::remove(file); }
    ~Desk() { std::filesystem::remove(file); }

    Screens screens() {
        Screens all;
        for (auto* state : {&large, &small, &laptop}) all.push_back(std::make_unique<FakeScreen>(*state));
        return all;
    }
    /// Each one starts from the file, like after a restart.
    Dimmer dimmer() const { return {file, [](const std::string&) {}}; }

    int brightness(State& state) { return state.values[Setting::brightness]; }
};

}  // namespace

TEST_CASE("brightness returns after a restart") {
    Desk desk;
    desk.dimmer().dim(desk.screens());
    CHECK(desk.brightness(desk.large) == 0);
    CHECK(desk.brightness(desk.small) == 0);
    CHECK(desk.brightness(desk.laptop) == 30);

    CHECK(desk.dimmer().restore(desk.screens()));
    CHECK(desk.brightness(desk.large) == 70);
    CHECK(desk.brightness(desk.small) == 60);

    desk.large.values[Setting::brightness] = 0;
    CHECK(desk.dimmer().restore(desk.screens()));
    CHECK(desk.brightness(desk.large) == 0);
}

TEST_CASE("a monitor that does not answer is restored later") {
    Desk desk;
    desk.dimmer().dim(desk.screens());
    desk.large.broken = true;
    CHECK_FALSE(desk.dimmer().restore(desk.screens()));
    CHECK(desk.brightness(desk.small) == 60);
    desk.large.broken = false;
    CHECK(desk.dimmer().restore(desk.screens()));
    CHECK(desk.brightness(desk.large) == 70);
}

TEST_CASE("dimming twice keeps the original brightness") {
    Desk desk;
    desk.dimmer().dim(desk.screens());
    desk.dimmer().dim(desk.screens());
    CHECK(desk.dimmer().restore(desk.screens()));
    CHECK(desk.brightness(desk.large) == 70);
}

TEST_CASE("a monitor that was turned up by hand is left alone") {
    Desk desk;
    desk.dimmer().dim(desk.screens());
    desk.large.values[Setting::brightness] = 25;
    CHECK(desk.dimmer().restore(desk.screens()));
    CHECK(desk.brightness(desk.large) == 25);
}

TEST_CASE("a brightness that cannot be saved is not changed") {
    Desk desk;
    Dimmer dimmer(desk.file / "missing" / "file", [](const std::string&) {});
    dimmer.dim(desk.screens());
    CHECK(desk.brightness(desk.large) == 70);
}

TEST_CASE("a damaged file is ignored") {
    Desk desk;
    std::ofstream(desk.file) << "500 LARGE\nnonsense\n";
    desk.large.values[Setting::brightness] = 0;
    CHECK(desk.dimmer().restore(desk.screens()));
    CHECK(desk.brightness(desk.large) == 0);
}
