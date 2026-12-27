#pragma once

#include "screen.hpp"

#include <functional>
#include <iosfwd>
#include <string_view>
#include <vector>

namespace exit_code {
inline constexpr int success = 0;
inline constexpr int failure = 1;  ///< A monitor could not be found, read or changed.
inline constexpr int usage = 2;    ///< The command line was wrong. Nothing was sent.
}  // namespace exit_code

/// Runs one command and returns the exit code. `args` excludes the program
/// name. `find_screens` is only called once the command line is known to be valid.
int run(const std::vector<std::string_view>& args,
        const std::function<vcpilot::Result<Screens>()>& find_screens,
        std::ostream& out, std::ostream& err);
