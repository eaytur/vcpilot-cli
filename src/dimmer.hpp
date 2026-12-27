#pragma once

#include "screen.hpp"

#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <string>

/// Turns the brightness of external monitors to 0 and back. The values to go
/// back to are kept in a file, so they survive a restart.
class Dimmer {
public:
    using Log = std::function<void(const std::string&)>;

    Dimmer(std::filesystem::path file, Log log);

    /// Works on all monitors at once, because Windows allows only a few
    /// seconds at shutdown. A monitor is only dimmed once its brightness is saved.
    void dim(const Screens& screens);

    /// Returns true when nothing is left to restore. Monitors that are missing
    /// or do not answer stay saved for the next call. A monitor that someone
    /// has turned up in the meantime is left alone.
    bool restore(const Screens& screens);

private:
    void dim_one(Screen& screen);
    bool save() const;

    std::filesystem::path file_;
    Log log_;
    std::mutex mutex_;  ///< Guards the members below, the file and the log.
    std::map<std::string, int> saved_;  ///< Percent by monitor ID.
};
