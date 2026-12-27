// Runs hidden from sign-in on. It turns the external monitors off when Windows
// shuts down or restarts.
//
// It has to be a program with a window: scheduled tasks and services are not
// told in time, or cannot reach the monitors from outside the user's session.

#include "screen.hpp"
#include "turn_off.hpp"

#ifndef UNICODE
#  define UNICODE
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace {

constexpr wchar_t window_class[] = L"vcpilot-agent";
constexpr UINT_PTR prepare_timer = 1;
constexpr UINT prepare_interval_ms = 3000;
constexpr int prepare_attempts = 40;  // two minutes, for monitors that wake slowly

std::optional<std::filesystem::path> data_folder() {
    std::array<wchar_t, 32768> base{};
    const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", base.data(),
                                                  static_cast<DWORD>(base.size()));
    if (length == 0 || length >= base.size()) return std::nullopt;
    auto folder = std::filesystem::path(base.data()) / L"vcpilot";
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (error) return std::nullopt;
    return folder;
}

class Agent {
public:
    explicit Agent(const std::filesystem::path& folder)
        : log_file_(folder / L"agent.log") {
        std::error_code ignored;
        if (std::filesystem::file_size(log_file_, ignored) > 100'000 && !ignored) {
            std::filesystem::remove(log_file_, ignored);
        }
    }

    bool start(HINSTANCE instance) {
        WNDCLASSW type{};
        type.lpfnWndProc = receive;
        type.hInstance = instance;
        type.lpszClassName = window_class;
        if (!RegisterClassW(&type)) return false;
        // A message-only window would not be told about a shutdown.
        window_ = CreateWindowExW(0, window_class, L"vcpilot", 0, 0, 0, 0, 0, nullptr, nullptr,
                                  instance, this);
        if (!window_) return false;
        log("started");
        prepare_soon();
        return true;
    }

private:
    static LRESULT CALLBACK receive(HWND window, UINT message, WPARAM wide, LPARAM narrow) {
        if (message == WM_NCCREATE) {
            const auto* create = reinterpret_cast<CREATESTRUCTW*>(narrow);
            SetWindowLongPtrW(window, GWLP_USERDATA,
                              reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        }
        auto* agent = reinterpret_cast<Agent*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        return agent ? agent->handle(window, message, wide, narrow)
                     : DefWindowProcW(window, message, wide, narrow);
    }

    LRESULT handle(HWND window, UINT message, WPARAM wide, LPARAM narrow) {
        switch (message) {
            case WM_QUERYENDSESSION:
                log(std::format("Windows asks to end the session, flags {:#x}",
                                static_cast<std::uint32_t>(narrow)));
                if (!stays_on(narrow)) ShutdownBlockReasonCreate(window, L"Turning the monitors off");
                return TRUE;
            case WM_ENDSESSION:
                log(std::format("the session {}, flags {:#x}", wide ? "ends" : "goes on",
                                static_cast<std::uint32_t>(narrow)));
                if (wide && !stays_on(narrow)) shut_down();
                ShutdownBlockReasonDestroy(window);
                return 0;
            case WM_DISPLAYCHANGE:
                screens_.clear();
                prepare_soon();
                return 0;
            case WM_TIMER:
                if (wide == prepare_timer) prepare();
                return 0;
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            default:
                return DefWindowProcW(window, message, wide, narrow);
        }
    }

    /// Signing out keeps the PC on, and so does an installer that asks programs
    /// to close. Windows can use the same flag as the installer in a shutdown.
    static bool stays_on(LPARAM flags) {
        if (flags & ENDSESSION_LOGOFF) return true;
        return (flags & ENDSESSION_CLOSEAPP) && !GetSystemMetrics(SM_SHUTTINGDOWN);
    }

    void shut_down() {
        const auto begin = std::chrono::steady_clock::now();
        KillTimer(window_, prepare_timer);
        if (screens_.empty()) find_screens();
        turn_off_all(std::move(screens_), connected_screens,
                     [this](const std::string& line) { log(line); });
        const auto took = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - begin);
        log(std::format("shutdown handled in {} ms", took.count()));
    }

    void prepare_soon() {
        attempts_left_ = prepare_attempts;
        SetTimer(window_, prepare_timer, prepare_interval_ms, nullptr);
    }

    /// Asks the monitors now what would take too long during a shutdown.
    void prepare() {
        find_screens();
        bool ready = !screens_.empty();
        for (const auto& screen : screens_) {
            if (screen->info().kind == vcpilot::MonitorKind::external) {
                ready = screen->prepare_turn_off().has_value() && ready;
            }
        }
        if (ready) log("ready");
        if (ready || --attempts_left_ <= 0) KillTimer(window_, prepare_timer);
    }

    void find_screens() {
        auto found = connected_screens();
        if (found) {
            screens_ = std::move(*found);
        } else {
            screens_.clear();
            log("listing the monitors failed, " + found.error().message);
        }
    }

    void log(const std::string& line) {
        const std::lock_guard lock(log_mutex_);
        SYSTEMTIME now{};
        GetLocalTime(&now);
        std::ofstream(log_file_, std::ios::app)
            << std::format("{:04}-{:02}-{:02} {:02}:{:02}:{:02}  {}\n", now.wYear, now.wMonth,
                           now.wDay, now.wHour, now.wMinute, now.wSecond, line);
    }

    std::filesystem::path log_file_;
    std::mutex log_mutex_;
    Screens screens_;
    HWND window_ = nullptr;
    int attempts_left_ = 0;
};

/// Closes the running agent and waits until its file can be replaced.
int quit_running() {
    const HWND window = FindWindowW(window_class, nullptr);
    if (!window) return EXIT_SUCCESS;
    DWORD id = 0;
    GetWindowThreadProcessId(window, &id);
    const HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, id);
    PostMessageW(window, WM_CLOSE, 0, 0);
    if (!process) return EXIT_FAILURE;
    const DWORD result = WaitForSingleObject(process, 15000);
    CloseHandle(process);
    return result == WAIT_OBJECT_0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

}  // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR arguments, int) {
    if (std::string_view(arguments) == "--quit") return quit_running();

    CreateMutexW(nullptr, FALSE, L"Local\\vcpilot-agent");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return EXIT_SUCCESS;

    const auto folder = data_folder();
    if (!folder) return EXIT_FAILURE;

    // Be told before other programs. One that hangs could otherwise use up the
    // time, or make Windows end this one without a word.
    SetProcessShutdownParameters(0x3FF, 0);

    Agent agent(*folder);
    if (!agent.start(instance)) return EXIT_FAILURE;
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) DispatchMessageW(&message);
    return EXIT_SUCCESS;
}
