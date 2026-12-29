// ==WindhawkMod==
// @id              double-tap-caps-lock
// @name            Double-Tap Caps Lock
// @description     Double-tap Caps Lock to prevent accidental toggles. Optionally show a brief on-screen status when the lock changes.
// @version         2.0.0
// @author          Ved Patel
// @github          https://github.com/knightrider-GH
// @include         windhawk.exe
// @compilerOptions -luser32 -lshell32 -lgdi32 -lgdiplus -ladvapi32
// @license         MIT
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Double-Tap Caps Lock

**Caps Lock, only when you mean it.**

It's easy to hit Caps Lock while reaching for Shift or Tab, and you often don't
notice until a whole sentence comes out in capitals. With this mod, a single
press does nothing. Double-tap Caps Lock to turn it on and double-tap again to
turn it off.

If you chose **Press the SHIFT key** under **To turn off Caps Lock** in
Windows, double-tap Caps Lock to turn it on and press either Shift key once
to turn it off. The mod leaves this Windows setting alone.

![Double-Tap Caps Lock: a single press is ignored, a double tap toggles Caps Lock](https://raw.githubusercontent.com/knightrider-GH/double-tap-caps-lock/main/double-tap-caps-lock-demo.gif)

## Keyboard behavior

With the default Windows setting for turning Caps Lock off, the physical
keyboard works as follows.

| Action | Without the mod | With Double-Tap Caps Lock |
| --- | --- | --- |
| Press Caps Lock once | Caps Lock toggles | Nothing happens |
| Double-tap Caps Lock within the interval | Toggles twice, ends where it started | Caps Lock toggles |
| Hold Caps Lock | Caps Lock toggles | Nothing happens |
| Caps Lock, another key, Caps Lock | Toggles twice | Caps Lock stays unchanged and the other key works normally |
| Two presses further apart than the interval | Toggles twice | Nothing happens |
| Shift + letter | Normal | Normal |
| Any other key | Normal | Normal |

Both taps must start in the same foreground window. Auto-repeat or
pressing another key cancels a pending pair. Enabling or disabling the mod
preserves the current Caps Lock state.

## Settings

Open Windhawk, select **Double-Tap Caps Lock**, then **Settings**.

**Double-tap interval (ms)** sets the longest time between the two presses.
The default is 400 ms. Choose a value from 150 to 1000 ms. Increase it if
double taps are missed, or decrease it if you get accidental toggles.

**Caps Lock notification** is disabled by default. Choose **On and off**
to see both changes or **On only** to see just the reminder when Caps Lock
turns on. A single tap, holding the key or saving settings shows nothing.

Choose **Bottom center**, **Top center** or **Bottom right** on the active
monitor. The message stays for 0.8, 1.2 or 2 seconds. It follows the Windows
theme, takes no focus and makes no sound. Fast changes share one popup.

Changes apply when you click **Save settings**.

## Compatibility and limitations

- The mod runs in Windhawk's own process and uses a low-level keyboard hook.
  Windows doesn't pass key presses to such a hook while an app running as
  administrator is in focus, so Caps Lock behaves normally there. (This
  doesn't apply to portable Windhawk started as administrator.)
- On secure screens such as the sign-in screen, the lock screen and UAC
  prompts, Caps Lock behaves normally. Changes outside the hook may not
  produce a notification.
- Caps Lock events that Windows marks as injected, such as those from
  scripts or on-screen keyboards, pass through without a double tap. They
  cancel a pending tap on the physical keyboard.
- Enable only one copy of this mod. Disable any local forks before
  installing the catalog version.
- Other tools that remap Caps Lock (for example AutoHotkey scripts or
  PowerToys Keyboard Manager) may conflict. Use one remapper for Caps Lock at
  a time.
- Use one keyboard per pair. Windows delivers a combined stream of key
  events here, so overlapping keyboards cannot always be distinguished.

## Privacy and performance

- No keystrokes are recorded, stored or sent anywhere. The mod only checks
  the Caps Lock event, timing, foreground window and whether another key
  was pressed. Notifications check the lock state after the key event.
- No simulated keystrokes, no continuous keyboard polling and no additional
  software.
- Open source under the MIT license.

## Feedback

[Report an issue](https://github.com/knightrider-GH/double-tap-caps-lock/issues)
with your Windows and Windhawk versions and the steps to reproduce it.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- DoubleTapMs: 400
  $name: Double-tap interval (ms)
  $description: >-
    The longest time allowed from the first Caps Lock press to the second, in
    milliseconds. Raise it if double taps aren't registering, lower it if you
    still get accidental toggles. Range: 150 to 1000.
  #! $min: 150
  #! $max: 1000
- Notification: disabled
  $name: Caps Lock notification
  $description: Show a silent reminder when Caps Lock changes.
  $options:
  - disabled: Disabled
  - both: On and off
  - onOnly: On only
- Position: bottomCenter
  $name: Notification position
  $options:
  - bottomCenter: Bottom center
  - topCenter: Top center
  - bottomRight: Bottom right
- Duration: normal
  $name: Notification duration
  $options:
  - short: 0.8 seconds
  - normal: 1.2 seconds
  - long: 2 seconds
*/
// ==/WindhawkModSettings==

#include <windows.h>
#include <shellapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include <atomic>
#include <cwchar>

namespace smartcaps {

// Hook-thread state. Match the release to its press even when Shift or
// software injects a separate Caps Lock pair while the key is held.
class TapGate {
    enum class Press { Up, Blocked, Passed, AlreadyDown };
    Press press_ = Press::Up;
    bool pending_ = false;
    DWORD first_ = 0;
    unsigned interval_ = 0;
    HWND window_ = nullptr;
    ULONGLONG lastDown_ = 0;

public:
    explicit TapGate(bool alreadyDown = false)
        : press_(alreadyDown ? Press::AlreadyDown : Press::Up),
          lastDown_(alreadyDown ? GetTickCount64() : 0) {}

    void cancel() { pending_ = false; }

    void bypassCaps(bool down) {
        if (down) {
            cancel();
        } else if (press_ == Press::AlreadyDown) {
            // The key held at startup might itself have been injected.
            press_ = Press::Up;
        }
    }

    bool allowCaps(bool down, DWORD time, unsigned interval) {
        if (!down) {
            const bool pass = press_ != Press::Blocked;
            press_ = Press::Up;
            return pass;
        }

        // Only use delivery time for stale state. Use the original event
        // timestamps for the double tap, including DWORD rollover.
        const ULONGLONG now = GetTickCount64();
        const ULONGLONG idle = now - lastDown_;
        lastDown_ = now;
        if (press_ != Press::Up) {
            // A hook cannot tell an overlapping keyboard from auto-repeat.
            // Disarm the pending tap in either case.
            cancel();
            // If Windows saw the down, we still owe it the matching up,
            // even after a slow repeat or a pause during sleep. Only a
            // previously blocked down can safely restart after a lost up.
            if (press_ != Press::Blocked || idle <= 2000) return false;
        }

        HWND window = GetForegroundWindow();
        if (pending_ && window && window == window_ &&
            interval == interval_ && time - first_ <= interval &&
            idle < (1ULL << 31)) {
            cancel();
            press_ = Press::Passed;
            return true;
        }

        first_ = time;
        interval_ = interval;
        window_ = window;
        pending_ = window != nullptr;
        press_ = Press::Blocked;
        return false;
    }
};

constexpr unsigned intervalMs(int value) {
    return value <= 0 ? 400u : value < 150 ? 150u :
           value > 1000 ? 1000u : static_cast<unsigned>(value);
}

// With the Windows "Press the SHIFT key" option, either Shift key can
// generate a VK_CAPITAL down/up pair with scan code 0x23A, not the usual
// 0x3A. Windows does not set LLKHF_INJECTED on that pair. Match the exact
// observed code only for Caps Lock. Never intercept Shift itself.
constexpr DWORD kShiftUnlockScanCode = 0x23A;

static TapGate gate;
static std::atomic<unsigned> interval{400};
static HANDLE stopEvent, readyEvent, worker;
static DWORD startupError;

// The hook only queues a state check. Painting, DPI, theme and expiry are
// handled on their own thread. No thread is started for the default settings.
namespace notice {
enum Mode : BYTE { Disabled, Both, OnOnly };
enum Position : BYTE { BottomCenter, TopCenter, BottomRight };
struct Options {
    Mode mode;
    Position position;
    WORD duration;
};
static std::atomic<Options> options{Options{Disabled, BottomCenter, 1200}};
static std::atomic<DWORD> threadId{0};
static HANDLE thread;
constexpr UINT kCheck = WM_APP + 1, kReset = WM_APP + 2;

struct Palette {
    DWORD background, edge, ink, accent;
};

Palette colors(bool on) {
    HIGHCONTRASTW hc{sizeof(hc)};
    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) &&
        (hc.dwFlags & HCF_HIGHCONTRASTON)) {
        auto systemColor = [](int index) {
            COLORREF c = GetSysColor(index);
            return 0xff000000u | (GetRValue(c) << 16) |
                   (GetGValue(c) << 8) | GetBValue(c);
        };
        DWORD ink = systemColor(COLOR_WINDOWTEXT);
        return {systemColor(COLOR_WINDOW), ink, ink, ink};
    }
    DWORD light = 1, size = sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER,
                 L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
    return light ? Palette{0xfffafafa, 0xffc9c9c9, 0xff1b1b1b,
                           on ? 0xff0067c0u : 0xff606060u}
                 : Palette{0xff252525, 0xff505050, 0xfffafafa,
                           on ? 0xff60cdffu : 0xffbdbdbdu};
}

PCWSTR label(bool on) { return on ? L"Caps Lock on" : L"Caps Lock off"; }

constexpr int width = 156, height = 44;
bool draw(void* pixels, int w, int h, bool on, Palette p) {
    using namespace Gdiplus;
    Bitmap bitmap(w, h, w * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(pixels));
    Graphics g(&bitmap);
    if (bitmap.GetLastStatus() != Ok || g.GetLastStatus() != Ok) return false;
    g.Clear(Color(0, 0, 0, 0));
    g.ScaleTransform(REAL(w) / width, REAL(h) / height);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    GraphicsPath box;
    box.AddArc(1, 1, 18, 18, 180, 90);
    box.AddArc(width - 19, 1, 18, 18, 270, 90);
    box.AddArc(width - 19, height - 19, 18, 18, 0, 90);
    box.AddArc(1, height - 19, 18, 18, 90, 90);
    box.CloseFigure();
    SolidBrush background(p.background), ink(p.ink), accent(p.accent);
    Pen edge(p.edge, 1.0f);
    if (g.FillPath(&background, &box) != Ok) return false;
    g.DrawPath(&edge, &box);

    const Point arrow[] = {{24, 13}, {32, 21}, {28, 21}, {28, 26},
                           {20, 26}, {20, 21}, {16, 21}};
    if (on) {
        g.FillPolygon(&accent, arrow, 7);
    } else {
        Pen outline(p.accent, 1.5f);
        outline.SetLineJoin(LineJoinRound);
        g.DrawPolygon(&outline, arrow, 7);
    }
    g.FillRectangle(&accent, 20, 29, 8, 2);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    Gdiplus::Font font(L"Segoe UI Semibold", 15.0f, FontStyleRegular, UnitPixel);
    Gdiplus::Font fallback(L"Segoe UI", 15.0f, FontStyleRegular, UnitPixel);
    StringFormat format;
    format.SetLineAlignment(StringAlignmentCenter);
    format.SetFormatFlags(StringFormatFlagsNoWrap);
    return g.DrawString(label(on), -1, font.IsAvailable() ? &font : &fallback,
                        RectF(41, 0, width - 45, height), &format, &ink) == Ok;
}

bool show(HWND popup, bool on, Position position) {
    HWND active = GetForegroundWindow();
    HMONITOR monitor = MonitorFromWindow(active, MONITOR_DEFAULTTONEAREST);
    MONITORINFO info{sizeof(info)};
    if (!monitor || !GetMonitorInfoW(monitor, &info)) return false;
    RECT work = info.rcWork;
    // Ask for the DPI of our own per-monitor-aware window, including when
    // the active application is not DPI aware.
    if (MonitorFromWindow(popup, MONITOR_DEFAULTTONULL) != monitor) {
        ShowWindow(popup, SW_HIDE);
        SetWindowPos(popup, nullptr, work.left, work.top, 1, 1,
                     SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOREDRAW);
    }
    static auto getDpi = reinterpret_cast<decltype(&GetDpiForWindow)>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"));
    UINT dpi = getDpi ? getDpi(popup) : 96;
    if (!dpi) dpi = 96;
    SIZE size{MulDiv(width, dpi, 96), MulDiv(height, dpi, 96)};
    int margin = MulDiv(28, dpi, 96);
    POINT dst{work.left + (work.right - work.left - size.cx) / 2,
              work.bottom - margin - size.cy};
    if (position == TopCenter) dst.y = work.top + margin;
    if (position == BottomRight) dst.x = work.right - margin - size.cx;
    if (dst.x < work.left || dst.y < work.top || dst.y + size.cy > work.bottom)
        return false;

    BITMAPINFO bi{};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), size.cx, -size.cy, 1, 32, BI_RGB};
    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) return false;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    bool ok = false;
    if (bmp && bits && draw(bits, size.cx, size.cy, on, colors(on))) {
        HGDIOBJ old = SelectObject(dc, bmp);
        POINT src{};
        BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        ok = UpdateLayeredWindow(popup, nullptr, &dst, &size, dc, &src, 0,
                                 &blend, ULW_ALPHA) != FALSE;
        SelectObject(dc, old);
    }
    if (bmp) DeleteObject(bmp);
    DeleteDC(dc);
    if (ok) {
        SetWindowTextW(popup, label(on));
        ShowWindow(popup, SW_SHOWNOACTIVATE);
    }
    return ok;
}

DWORD WINAPI display(LPVOID) {
    auto setDpi = reinterpret_cast<decltype(&SetThreadDpiAwarenessContext)>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetThreadDpiAwarenessContext"));
    if (setDpi) setDpi(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartupInput init;
    if (Gdiplus::GdiplusStartup(&token, &init, nullptr) != Gdiplus::Ok) return 1;
    HWND popup = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOPMOST |
                                     WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW,
                                 L"STATIC", L"", WS_POPUP, 0, 0, 1, 1, nullptr,
                                 nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!popup) {
        Gdiplus::GdiplusShutdown(token);
        return 1;
    }

    threadId.store(GetCurrentThreadId());
    ULONGLONG check = 0, hide = 0;
    bool before = false;
    int retries = 0;
    auto dismiss = [&]() {
        if (hide) ShowWindow(popup, SW_HIDE);
        hide = 0;
    };
    for (;;) {
        ULONGLONG now = GetTickCount64();
        ULONGLONG next = check && (!hide || check < hide) ? check : hide;
        DWORD wait = !next ? INFINITE : next > now ? DWORD(next - now) : 0;
        DWORD result = MsgWaitForMultipleObjectsEx(1, &stopEvent, wait,
                                                   QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        if (result == WAIT_OBJECT_0 || result == WAIT_FAILED) break;

        MSG msg{};
        // Refresh the thread's input state before reading the toggle bit.
        if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) break;
            if (!msg.hwnd && msg.message == kReset) {
                check = 0;
                dismiss();
            } else if (!msg.hwnd && msg.message == kCheck) {
                if (GetTickCount() - DWORD(msg.lParam) < 250) {
                    before = msg.wParam != 0;
                    retries = 2;
                    check = GetTickCount64() + 32;
                }
            } else {
                DispatchMessageW(&msg);
            }
        }

        now = GetTickCount64();
        Options cfg = options.load();
        if (cfg.mode == Disabled) {
            check = 0;
            dismiss();
            continue;
        }
        if (hide && now >= hide) dismiss();
        if (check && now >= check) {
            check = 0;
            bool on = (GetKeyState(VK_CAPITAL) & 1) != 0;
            if (on == before) {
                // For example, pressing Caps again under Shift-to-unlock may
                // leave it on. Never predict the result of a permitted press.
                if (retries-- > 0) check = now + 32;
            } else if ((!on && cfg.mode == OnOnly) ||
                       !show(popup, on, cfg.position)) {
                dismiss();
            } else {
                hide = GetTickCount64() + cfg.duration;
            }
        }
    }
    threadId.store(0);
    DestroyWindow(popup);
    Gdiplus::GdiplusShutdown(token);
    return 0;
}

int choice(PCWSTR key, PCWSTR first, PCWSTR second) {
    PCWSTR value = Wh_GetStringSetting(key);
    if (!value) return 0;
    int result = wcscmp(value, first) == 0 ? 1 : wcscmp(value, second) == 0 ? 2 : 0;
    Wh_FreeStringSetting(value);
    return result;
}

void join() {
    if (thread) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
        thread = nullptr;
    }
}

void configure() {
    int duration = choice(L"Duration", L"short", L"long");
    Options cfg{
        Mode(choice(L"Notification", L"both", L"onOnly")),
        Position(choice(L"Position", L"topCenter", L"bottomRight")),
        WORD(duration == 1 ? 800 : duration == 2 ? 2000 : 1200)};
    options.store(cfg);
    if (thread && WaitForSingleObject(thread, 0) == WAIT_OBJECT_0) join();
    DWORD id = threadId.load();
    if (id) PostThreadMessageW(id, kReset, 0, 0);
    if (!thread && cfg.mode != Disabled && stopEvent)
        thread = CreateThread(nullptr, 0, display, nullptr, 0, nullptr);
}
}  // namespace notice

LRESULT CALLBACK keyboard(int code, WPARAM message, LPARAM data) {
    if (code == HC_ACTION) {
        const bool down = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
        const bool up = message == WM_KEYUP || message == WM_SYSKEYUP;
        if (down || up) {
            const auto* event = reinterpret_cast<const KBDLLHOOKSTRUCT*>(data);
            if (event->vkCode == VK_CAPITAL) {
                if ((event->flags & LLKHF_INJECTED) ||
                    event->scanCode == kShiftUnlockScanCode) {
                    gate.bypassCaps(down);
                } else {
                    // Time the original events, not callback delivery. DWORD
                    // subtraction also works across a timestamp wraparound.
                    unsigned ms = interval.load(std::memory_order_relaxed);
                    if (!gate.allowCaps(down, event->time, ms)) {
                        return 1;
                    }
                }
                if (down) {
                    // The callback runs before the toggle. Let Windows finish,
                    // then verify the state off the input thread.
                    DWORD ui = notice::threadId.load(std::memory_order_relaxed);
                    if (ui && notice::options.load().mode != notice::Disabled) {
                        bool before = (GetKeyState(VK_CAPITAL) & 1) != 0;
                        auto result = CallNextHookEx(nullptr, code, message, data);
                        if (!result) {
                            PostThreadMessageW(ui, notice::kCheck, before, GetTickCount());
                        }
                        return result;
                    }
                }
            } else if (down) {
                gate.cancel();
            }
        }
    }
    return CallNextHookEx(nullptr, code, message, data);
}

DWORD WINAPI run(LPVOID) {
    MSG msg{};
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);
    HMODULE module = nullptr;
    HHOOK hook = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&keyboard), &module)) {
        hook = SetWindowsHookExW(WH_KEYBOARD_LL, keyboard, module, 0);
    }
    if (!hook) {
        startupError = GetLastError();
        if (!startupError) startupError = ERROR_GEN_FAILURE;
        SetEvent(readyEvent);
        return 1;
    }

    gate = TapGate((GetAsyncKeyState(VK_CAPITAL) & 0x8000) != 0);
    startupError = ERROR_SUCCESS;
    SetEvent(readyEvent);
    // Low-level keyboard callbacks run on this thread as sent messages.
    while (MsgWaitForMultipleObjectsEx(1, &stopEvent, INFINITE, QS_ALLINPUT,
                                       MWMO_INPUTAVAILABLE) == WAIT_OBJECT_0 + 1) {
        if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) break;
            DispatchMessageW(&msg);
        }
    }
    UnhookWindowsHookEx(hook);
    return 0;
}

void stop() {
    if (stopEvent) SetEvent(stopEvent);
    if (worker) {
        WaitForSingleObject(worker, INFINITE);
        CloseHandle(worker);
        worker = nullptr;
    }
    notice::join();
    if (readyEvent) CloseHandle(readyEvent);
    if (stopEvent) CloseHandle(stopEvent);
    readyEvent = stopEvent = nullptr;
}
}  // namespace smartcaps

void WhTool_ModSettingsChanged() {
    smartcaps::interval.store(smartcaps::intervalMs(Wh_GetIntSetting(L"DoubleTapMs")),
                              std::memory_order_relaxed);
    smartcaps::notice::configure();
}

BOOL WhTool_ModInit() {
    using namespace smartcaps;
    stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    readyEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (stopEvent && readyEvent) {
        WhTool_ModSettingsChanged();
        worker = CreateThread(nullptr, 0, run, nullptr, 0, nullptr);
    }
    if (!worker) {
        Wh_Log(L"Could not start Double-Tap Caps Lock (error %lu)", GetLastError());
        stop();
        return FALSE;
    }

    HANDLE startup[] = {readyEvent, worker};
    DWORD status = WaitForMultipleObjects(2, startup, FALSE, 10000);
    if (status != WAIT_OBJECT_0 || startupError) {
        Wh_Log(L"Caps Lock hook unavailable (error %lu)",
               status == WAIT_OBJECT_0 ? startupError : status);
        stop();
        return FALSE;
    }
    return TRUE;
}

void WhTool_ModUninit() {
    smartcaps::stop();
}

// Official Windhawk 1.7.3-compatible tool launcher, from the Windhawk wiki.

////////////////////////////////////////////////////////////////////////////////
// Windhawk tool mod implementation for mods which don't need to inject to other
// processes or hook other functions. Context:
// https://github.com/ramensoftware/windhawk/wiki/Mods-as-tools:-Running-mods-in-a-dedicated-process
//
// The mod will load and run in a dedicated windhawk.exe process.
//
// Paste the code below as part of the mod code, and use these callbacks:
// * WhTool_ModInit
// * WhTool_ModSettingsChanged
// * WhTool_ModUninit
//
// Currently, other callbacks are not supported.

bool g_isToolModProcessLauncher;
HANDLE g_toolModProcessMutex;

void WINAPI EntryPoint_Hook() {
    Wh_Log(L">");
    ExitThread(0);
}

BOOL Wh_ModInit() {
    DWORD sessionId;
    if (ProcessIdToSessionId(GetCurrentProcessId(), &sessionId) &&
        sessionId == 0) {
        return FALSE;
    }

    bool isExcluded = false;
    bool isToolModProcess = false;
    bool isCurrentToolModProcess = false;
    int argc;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLine(), &argc);
    if (!argv) {
        Wh_Log(L"CommandLineToArgvW failed");
        return FALSE;
    }

    for (int i = 1; i < argc; i++) {
        if (wcscmp(argv[i], L"-service") == 0 ||
            wcscmp(argv[i], L"-service-start") == 0 ||
            wcscmp(argv[i], L"-service-stop") == 0) {
            isExcluded = true;
            break;
        }
    }

    for (int i = 1; i < argc - 1; i++) {
        if (wcscmp(argv[i], L"-tool-mod") == 0) {
            isToolModProcess = true;
            if (wcscmp(argv[i + 1], WH_MOD_ID) == 0) {
                isCurrentToolModProcess = true;
            }
            break;
        }
    }

    LocalFree(argv);

    if (isExcluded) {
        return FALSE;
    }

    if (isCurrentToolModProcess) {
        g_toolModProcessMutex =
            CreateMutex(nullptr, TRUE, L"windhawk-tool-mod_" WH_MOD_ID);
        if (!g_toolModProcessMutex) {
            Wh_Log(L"CreateMutex failed");
            ExitProcess(1);
        }

        if (GetLastError() == ERROR_ALREADY_EXISTS) {
            Wh_Log(L"Tool mod already running (%s)", WH_MOD_ID);
            ExitProcess(1);
        }

        if (!WhTool_ModInit()) {
            ExitProcess(1);
        }

        IMAGE_DOS_HEADER* dosHeader =
            (IMAGE_DOS_HEADER*)GetModuleHandle(nullptr);
        IMAGE_NT_HEADERS* ntHeaders =
            (IMAGE_NT_HEADERS*)((BYTE*)dosHeader + dosHeader->e_lfanew);

        DWORD entryPointRVA = ntHeaders->OptionalHeader.AddressOfEntryPoint;
        void* entryPoint = (BYTE*)dosHeader + entryPointRVA;

        Wh_SetFunctionHook(entryPoint, (void*)EntryPoint_Hook, nullptr);
        return TRUE;
    }

    if (isToolModProcess) {
        return FALSE;
    }

    g_isToolModProcessLauncher = true;
    return TRUE;
}

void Wh_ModAfterInit() {
    if (!g_isToolModProcessLauncher) {
        return;
    }

    WCHAR currentProcessPath[MAX_PATH];
    switch (GetModuleFileName(nullptr, currentProcessPath,
                              ARRAYSIZE(currentProcessPath))) {
        case 0:
        case ARRAYSIZE(currentProcessPath):
            Wh_Log(L"GetModuleFileName failed");
            return;
    }

    WCHAR
    commandLine[MAX_PATH + 2 +
                (sizeof(L" -tool-mod \"" WH_MOD_ID "\"") / sizeof(WCHAR)) - 1];
    swprintf_s(commandLine, L"\"%s\" -tool-mod \"%s\"", currentProcessPath,
               WH_MOD_ID);

    HMODULE kernelModule = GetModuleHandle(L"kernelbase.dll");
    if (!kernelModule) {
        kernelModule = GetModuleHandle(L"kernel32.dll");
        if (!kernelModule) {
            Wh_Log(L"No kernelbase.dll/kernel32.dll");
            return;
        }
    }

    using CreateProcessInternalW_t = BOOL(WINAPI*)(
        HANDLE hUserToken, LPCWSTR lpApplicationName, LPWSTR lpCommandLine,
        LPSECURITY_ATTRIBUTES lpProcessAttributes,
        LPSECURITY_ATTRIBUTES lpThreadAttributes, WINBOOL bInheritHandles,
        DWORD dwCreationFlags, LPVOID lpEnvironment, LPCWSTR lpCurrentDirectory,
        LPSTARTUPINFOW lpStartupInfo,
        LPPROCESS_INFORMATION lpProcessInformation,
        PHANDLE hRestrictedUserToken);
    CreateProcessInternalW_t pCreateProcessInternalW =
        (CreateProcessInternalW_t)GetProcAddress(kernelModule,
                                                 "CreateProcessInternalW");
    if (!pCreateProcessInternalW) {
        Wh_Log(L"No CreateProcessInternalW");
        return;
    }

    STARTUPINFO si{
        .cb = sizeof(STARTUPINFO),
        .dwFlags = STARTF_FORCEOFFFEEDBACK,
    };
    PROCESS_INFORMATION pi;
    if (!pCreateProcessInternalW(nullptr, currentProcessPath, commandLine,
                                 nullptr, nullptr, FALSE, NORMAL_PRIORITY_CLASS,
                                 nullptr, nullptr, &si, &pi, nullptr)) {
        Wh_Log(L"CreateProcess failed");
        return;
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
}

void Wh_ModSettingsChanged() {
    if (g_isToolModProcessLauncher) {
        return;
    }

    WhTool_ModSettingsChanged();
}

void Wh_ModUninit() {
    if (g_isToolModProcessLauncher) {
        return;
    }

    WhTool_ModUninit();
    ExitProcess(0);
}
