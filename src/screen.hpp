#pragma once

#include <vcpilot/vcpilot.hpp>

#include <memory>
#include <string>
#include <vector>

enum class Setting { brightness, contrast, volume };

/// What the commands need from a monitor.
class Screen {
public:
    virtual ~Screen() = default;
    virtual const vcpilot::MonitorInfo& info() const = 0;
    virtual vcpilot::Result<int> get(Setting setting) const = 0;
    virtual vcpilot::Result<void> set(Setting setting, int percent) = 0;

    /// Reads what turn_off() needs to know, so that it is quick later.
    virtual vcpilot::Result<void> prepare_turn_off() = 0;
    /// Full off, or standby on monitors without it. The monitor may need its
    /// button to come back, and some monitors hang until their power is cut.
    virtual vcpilot::Result<void> turn_off() = 0;
};

using Screens = std::vector<std::unique_ptr<Screen>>;

/// The monitors connected to this computer.
vcpilot::Result<Screens> connected_screens();
