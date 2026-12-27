#include "screen.hpp"

#include <utility>

namespace {

class ConnectedScreen final : public Screen {
public:
    explicit ConnectedScreen(vcpilot::Monitor monitor) : monitor_(std::move(monitor)) {}

    const vcpilot::MonitorInfo& info() const override { return monitor_.info(); }

    vcpilot::Result<int> get(Setting setting) const override {
        switch (setting) {
            case Setting::brightness: return monitor_.brightness();
            case Setting::contrast: return monitor_.contrast();
            case Setting::volume: return monitor_.volume();
        }
        std::unreachable();
    }

    vcpilot::Result<void> set(Setting setting, int percent) override {
        switch (setting) {
            case Setting::brightness: return monitor_.set_brightness(percent);
            case Setting::contrast: return monitor_.set_contrast(percent);
            case Setting::volume: return monitor_.set_volume(percent);
        }
        std::unreachable();
    }

    vcpilot::Result<void> prepare_turn_off() override {
        const auto supported = monitor_.supports(vcpilot::Feature::power);
        if (!supported) return std::unexpected(supported.error());
        if (!*supported) {
            return std::unexpected(vcpilot::Error{vcpilot::Errc::not_supported, {},
                                                  info().id + " offers no power control"});
        }
        return {};
    }

    vcpilot::Result<void> turn_off() override {
        // A power command is sent only once, because repeating it could reach a
        // monitor that is already dark. Some monitors ignore several commands in
        // a row, so first read something harmless until the monitor answers.
        if (const auto awake = monitor_.brightness(); !awake) return std::unexpected(awake.error());
        const auto done = monitor_.power_off();
        if (done || done.error().code != vcpilot::Errc::not_supported) return done;
        // Refused before anything was sent. Such monitors, for example Samsung's,
        // offer standby instead, and disconnect just the same.
        return monitor_.standby();
    }

private:
    vcpilot::Monitor monitor_;
};

}  // namespace

vcpilot::Result<Screens> connected_screens() {
    auto monitors = vcpilot::list_monitors();
    if (!monitors) return std::unexpected(monitors.error());
    Screens screens;
    for (auto& monitor : *monitors) {
        screens.push_back(std::make_unique<ConnectedScreen>(std::move(monitor)));
    }
    return screens;
}
