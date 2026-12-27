#pragma once

#include <vcpilot/vcpilot.hpp>

#include <memory>
#include <string>
#include <vector>

enum class Setting { brightness, contrast, volume };

/// What the commands need from a monitor. There is no way to send a power
/// command from here on purpose: they can hang some monitors.
class Screen {
public:
    virtual ~Screen() = default;
    virtual const vcpilot::MonitorInfo& info() const = 0;
    virtual vcpilot::Result<int> get(Setting setting) const = 0;
    virtual vcpilot::Result<void> set(Setting setting, int percent) = 0;
};

using Screens = std::vector<std::unique_ptr<Screen>>;

/// The monitors connected to this computer.
vcpilot::Result<Screens> connected_screens();
