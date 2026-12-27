#pragma once

#include "screen.hpp"

#include <functional>
#include <string>

/// Turns off all external monitors at once, because Windows allows only a few
/// seconds at shutdown.
///
/// A monitor that is just waking up can give an incomplete answer about what it
/// supports, and libvcpilot remembers that answer. So when a monitor seems to
/// have no power control, it is found again with `find_screens` and asked anew.
/// Nothing was sent to it until then. Any other monitor gets one command only.
///
/// `log` can be called from several threads.
void turn_off_all(Screens screens, const std::function<vcpilot::Result<Screens>()>& find_screens,
                  const std::function<void(const std::string&)>& log);
