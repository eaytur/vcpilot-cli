#include "dimmer.hpp"

#include <fstream>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

Dimmer::Dimmer(std::filesystem::path file, Log log) : file_(std::move(file)), log_(std::move(log)) {
    std::ifstream in(file_);
    int percent = 0;
    std::string id;
    while (in >> percent && in.get() == ' ' && std::getline(in, id)) {
        if (percent > 0 && percent <= 100 && !id.empty()) saved_[id] = percent;
    }
}

void Dimmer::dim(const Screens& screens) {
    std::vector<std::jthread> threads;
    for (const auto& screen : screens) {
        if (screen->info().kind == vcpilot::MonitorKind::external) {
            threads.emplace_back([this, &screen] { dim_one(*screen); });
        }
    }
}

void Dimmer::dim_one(Screen& screen) {
    const auto& id = screen.info().id;
    const auto percent = screen.get(Setting::brightness);
    {
        const std::lock_guard lock(mutex_);
        if (!percent) return log_(id + ": not dimmed, " + percent.error().message);
        if (*percent == 0) return log_(id + ": already at 0%");
        saved_[id] = *percent;
        if (!save()) return log_(id + ": not dimmed, its brightness could not be saved");
    }
    const auto done = screen.set(Setting::brightness, 0);
    const std::lock_guard lock(mutex_);
    log_(id + (done ? ": dimmed from " + std::to_string(*percent) + "%"
                    : ": dimming failed, " + done.error().message));
}

bool Dimmer::restore(const Screens& screens) {
    const std::lock_guard lock(mutex_);
    bool changed = false;
    for (const auto& screen : screens) {
        const auto& id = screen->info().id;
        const auto entry = saved_.find(id);
        if (entry == saved_.end()) continue;
        const auto now = screen->get(Setting::brightness);
        if (!now) {
            log_(id + ": not restored yet, " + now.error().message);
            continue;
        }
        if (*now == 0) {
            if (const auto done = screen->set(Setting::brightness, entry->second); !done) {
                log_(id + ": not restored yet, " + done.error().message);
                continue;
            }
            log_(id + ": restored to " + std::to_string(entry->second) + "%");
        }
        saved_.erase(entry);
        changed = true;
    }
    if (changed) save();
    return saved_.empty();
}

/// Writes a new file and swaps it in, so a power cut cannot leave half a file.
bool Dimmer::save() const {
    auto fresh = file_;
    fresh += ".new";
    {
        std::ofstream out(fresh, std::ios::trunc);
        for (const auto& [id, percent] : saved_) out << percent << ' ' << id << '\n';
        if (!out.flush()) return false;
    }
    std::error_code error;
    std::filesystem::rename(fresh, file_, error);
    return !error;
}
