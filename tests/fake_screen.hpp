#pragma once

#include "screen.hpp"

#include <map>
#include <optional>

/// A simulated monitor. The state outlives the screens that show it.
struct State {
    vcpilot::MonitorInfo info;
    std::map<Setting, int> values;
    bool broken = false;
    bool lacks_power = false;
    int times_off = 0;
};

class FakeScreen final : public Screen {
public:
    explicit FakeScreen(State& state) : state_(state) {}
    const vcpilot::MonitorInfo& info() const override { return state_.info; }

    vcpilot::Result<int> get(Setting setting) const override {
        if (auto error = check(setting)) return std::unexpected(*error);
        return state_.values.at(setting);
    }
    vcpilot::Result<void> set(Setting setting, int percent) override {
        if (auto error = check(setting)) return std::unexpected(*error);
        state_.values[setting] = percent;
        return {};
    }

    vcpilot::Result<void> prepare_turn_off() override { return {}; }
    vcpilot::Result<void> turn_off() override {
        if (auto error = check(Setting::brightness)) return std::unexpected(*error);
        if (state_.lacks_power) {
            return std::unexpected(vcpilot::Error{vcpilot::Errc::not_supported, {}, "unsupported"});
        }
        ++state_.times_off;
        return {};
    }

private:
    std::optional<vcpilot::Error> check(Setting setting) const {
        if (state_.broken) return vcpilot::Error{vcpilot::Errc::communication_failed, {}, "no answer"};
        if (!state_.values.contains(setting)) return vcpilot::Error{vcpilot::Errc::not_supported, {}, "unsupported"};
        return std::nullopt;
    }
    State& state_;
};
