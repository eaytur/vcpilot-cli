#include "turn_off.hpp"

#include <mutex>
#include <optional>
#include <set>
#include <thread>
#include <utility>
#include <vector>

namespace {

constexpr int max_rounds = 3;

}  // namespace

void turn_off_all(Screens screens, const std::function<vcpilot::Result<Screens>()>& find_screens,
                  const std::function<void(const std::string&)>& log) {
    std::optional<std::set<std::string>> wanted;  // empty: every external monitor
    for (int round = 1; round <= max_rounds; ++round) {
        std::mutex mutex;
        std::set<std::string> refused;
        {
            std::vector<std::jthread> threads;
            for (const auto& screen : screens) {
                const auto& info = screen->info();
                if (info.kind != vcpilot::MonitorKind::external) continue;
                if (wanted && !wanted->contains(info.id)) continue;
                threads.emplace_back([&log, &mutex, &refused, &screen] {
                    const auto& id = screen->info().id;
                    const auto done = screen->turn_off();
                    log(id + (done ? ": off" : ": failed, " + done.error().message));
                    if (!done && done.error().code == vcpilot::Errc::not_supported) {
                        const std::lock_guard lock(mutex);
                        refused.insert(id);
                    }
                });
            }
        }
        if (refused.empty() || round == max_rounds) return;

        wanted = std::move(refused);
        auto found = find_screens();
        if (!found) return log("listing the monitors failed, " + found.error().message);
        screens = std::move(*found);
    }
}
