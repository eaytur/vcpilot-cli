#include "cli.hpp"

#include <algorithm>
#include <charconv>
#include <expected>
#include <optional>
#include <ostream>
#include <string>
#include <utility>

namespace {

constexpr std::string_view help = R"(Control your monitors from the command line.

  vcpilot list
  vcpilot get <setting> [--monitor <name>]
  vcpilot set <setting> <percent> [--monitor <name>]
  vcpilot off --monitor <name>

Settings: brightness, contrast, volume. Percent is from 0 to 100.

--monitor takes an ID from "vcpilot list", or any part of an ID or model that
fits only one monitor. Without it, the command applies to every monitor that
has the setting.

"off" turns a monitor fully off, or puts it in standby if it has no full off.
You may need its button to turn it on again. A few monitors hang and need their power cord pulled.

Exit codes: 0 success, 1 a monitor failed, 2 wrong command line.
)";

enum class Action { help, list, get, set, off };

struct Command {
    Action action = Action::help;
    Setting setting = Setting::brightness;
    int percent = 0;
    std::optional<std::string_view> monitor;
};

template <class T>
using Parsed = std::expected<T, std::string>;

std::unexpected<std::string> wrong(std::string message) {
    return std::unexpected(std::move(message));
}

std::string quoted(std::string_view text) { return '"' + std::string(text) + '"'; }

Parsed<Setting> parse_setting(std::string_view text) {
    if (text == "brightness") return Setting::brightness;
    if (text == "contrast") return Setting::contrast;
    if (text == "volume") return Setting::volume;
    return wrong("unknown setting " + quoted(text) + ", use brightness, contrast or volume");
}

Parsed<int> parse_percent(std::string_view text) {
    int percent = 0;
    const char* end = text.data() + text.size();
    const auto [stopped, error] = std::from_chars(text.data(), end, percent);
    if (error != std::errc{} || stopped != end || percent < 0 || percent > 100) {
        return wrong(quoted(text) + " is not a whole number from 0 to 100");
    }
    return percent;
}

Parsed<Command> parse(const std::vector<std::string_view>& args) {
    Command command;
    std::vector<std::string_view> words;
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--help" || args[i] == "-h") return Command{};
        if (args[i] == "--monitor") {
            if (command.monitor) return wrong("--monitor can be given only once");
            if (++i == args.size() || args[i].empty()) return wrong("--monitor needs a name");
            command.monitor = args[i];
        } else if (args[i].starts_with("--")) {
            return wrong("unknown option " + quoted(args[i]));
        } else {
            words.push_back(args[i]);
        }
    }

    if (words.empty()) return wrong("no command given");
    std::size_t expected_words = 0;
    if (words[0] == "help") {
        return Command{};
    } else if (words[0] == "list") {
        command.action = Action::list;
        expected_words = 1;
        if (command.monitor) return wrong("list does not take --monitor");
    } else if (words[0] == "get") {
        command.action = Action::get;
        expected_words = 2;
    } else if (words[0] == "set") {
        command.action = Action::set;
        expected_words = 3;
    } else if (words[0] == "off") {
        command.action = Action::off;
        expected_words = 1;
        if (!command.monitor) return wrong("off needs --monitor");
    } else {
        return wrong("unknown command " + quoted(words[0]));
    }
    if (words.size() > expected_words) {
        return wrong("unexpected " + quoted(words[expected_words]));
    }

    if (expected_words >= 2) {
        if (words.size() < 2) return wrong(std::string(words[0]) + " needs a setting");
        const auto setting = parse_setting(words[1]);
        if (!setting) return wrong(setting.error());
        command.setting = *setting;
    }
    if (expected_words == 3) {
        if (words.size() < 3) return wrong("set needs a percentage");
        const auto percent = parse_percent(words[2]);
        if (!percent) return wrong(percent.error());
        command.percent = *percent;
    }
    return command;
}

/// Ignores upper and lower case, for ASCII only.
bool contains(std::string_view text, std::string_view part) {
    const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; };
    return !std::ranges::search(text, part, {}, lower, lower).empty();
}

Parsed<Screen*> find(const Screens& screens, std::string_view name) {
    std::vector<Screen*> matches;
    for (const auto& screen : screens) {
        const auto& info = screen->info();
        if (info.id == name) return screen.get();
        if (contains(info.id, name) || contains(info.model, name)) matches.push_back(screen.get());
    }
    if (matches.empty()) return wrong("no monitor matches " + quoted(name));
    if (matches.size() > 1) {
        std::string message = quoted(name) + " matches more than one monitor:";
        for (const auto* match : matches) message += "\n  " + match->info().id;
        return wrong(std::move(message));
    }
    return matches.front();
}

std::string label(const Screen& screen) {
    const auto& info = screen.info();
    return info.model.empty() ? info.id : info.id + "  " + info.model;
}

int list(const Screens& screens, std::ostream& out) {
    for (const auto& screen : screens) {
        const bool built_in = screen->info().kind == vcpilot::MonitorKind::built_in;
        out << label(*screen) << (built_in ? "  (laptop screen)\n" : "\n");
    }
    return exit_code::success;
}

int turn_off(Screen& screen, std::ostream& out, std::ostream& err) {
    if (const auto done = screen.turn_off(); !done) {
        err << label(screen) << "  failed: " << done.error().message << '\n';
        return exit_code::failure;
    }
    out << label(screen) << "  off\n";
    return exit_code::success;
}

int get_or_set(const Command& command, const std::vector<Screen*>& screens, std::ostream& out,
               std::ostream& err) {
    bool any_done = false;
    bool any_failed = false;
    for (auto* screen : screens) {
        std::optional<vcpilot::Error> error;
        int percent = command.percent;
        if (command.action == Action::get) {
            if (const auto value = screen->get(command.setting)) percent = *value;
            else error = value.error();
        } else if (const auto done = screen->set(command.setting, percent); !done) {
            error = done.error();
        }

        if (!error) {
            any_done = true;
            out << label(*screen) << "  " << percent << "%\n";
        } else if (error->code != vcpilot::Errc::not_supported) {
            any_failed = true;
            err << label(*screen) << "  failed: " << error->message << '\n';
        }
    }
    if (!any_done && !any_failed) {
        err << "vcpilot: "
            << (command.monitor ? "this monitor does" : "the connected monitors do")
            << " not support this setting\n";
    }
    return any_done && !any_failed ? exit_code::success : exit_code::failure;
}

}  // namespace

int run(const std::vector<std::string_view>& args,
        const std::function<vcpilot::Result<Screens>()>& find_screens, std::ostream& out,
        std::ostream& err) {
    const auto command = parse(args);
    if (!command) {
        err << "vcpilot: " << command.error() << "\nTry \"vcpilot --help\".\n";
        return exit_code::usage;
    }
    if (command->action == Action::help) {
        out << help;
        return exit_code::success;
    }

    const auto screens = find_screens();
    if (!screens) {
        err << "vcpilot: " << screens.error().message << '\n';
        return exit_code::failure;
    }
    if (screens->empty()) {
        err << "vcpilot: no monitors found\n";
        return exit_code::failure;
    }
    if (command->action == Action::list) return list(*screens, out);

    std::vector<Screen*> chosen;
    if (command->monitor) {
        const auto match = find(*screens, *command->monitor);
        if (!match) {
            err << "vcpilot: " << match.error() << '\n';
            return exit_code::failure;
        }
        if (command->action == Action::off) return turn_off(**match, out, err);
        chosen.push_back(*match);
    } else {
        for (const auto& screen : *screens) chosen.push_back(screen.get());
    }
    return get_or_set(*command, chosen, out, err);
}
