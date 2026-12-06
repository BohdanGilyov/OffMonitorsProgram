#include <windows.h>
#include <shellapi.h>
#include <strsafe.h>
#include "screens.h"

enum { FIRST_SCREEN = 1, RESTORE_ALL = 20, EXIT_APP, OPEN_URL, TRAY_ID = 1, TRAY_EVENT = WM_APP + 1 };
static const wchar_t app_name[] = L"OffMonitors";
static const wchar_t project_url[] = L"https://myblog-john.neocities.org/orangutang";
static BOOL shortcuts[MAX_SCREENS];
static BOOL restore_shortcut;
static BOOL url_shortcut;
static int screen_count;
static UINT taskbar_created;

static UINT toggle_key(int index)
{
    if (screen_count > 2)
        return (UINT)('1' + index);
    return index == 0 ? VK_OEM_4 : VK_OEM_6;
}

static void remove_hotkeys(HWND owner)
{
    for (int i = 0; i < screen_count; ++i) {
        if (shortcuts[i])
            UnregisterHotKey(owner, FIRST_SCREEN + i);
        shortcuts[i] = FALSE;
    }
}

static void refresh_displays(HWND owner)
{
    remove_hotkeys(owner);
    screen_count = screens_refresh();
    UINT mods = MOD_CONTROL | MOD_NOREPEAT;
    if (screen_count > 2)
        mods |= MOD_ALT;
    for (int i = 0; i < screen_count; ++i)
        shortcuts[i] = RegisterHotKey(owner, FIRST_SCREEN + i, mods, toggle_key(i));
}

static BOOL tray_icon(HWND owner, DWORD action)
{
    NOTIFYICONDATAW icon = {0};
    icon.cbSize = sizeof(icon);
    icon.hWnd = owner;
    icon.uID = TRAY_ID;
    if (action == NIM_ADD) {
        icon.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
        icon.hIcon = LoadIconW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(101));
        icon.uCallbackMessage = TRAY_EVENT;
        StringCchCopyW(icon.szTip, ARRAYSIZE(icon.szTip), L"OffMonitors - click for controls");
    }
    return Shell_NotifyIconW(action, &icon);
}

static void open_project_page(HWND owner)
{
    HINSTANCE result = ShellExecuteW(owner, L"open", project_url, NULL, NULL, SW_SHOWNORMAL);
    if ((INT_PTR)result <= 32)
        MessageBoxW(owner, L"Could not open the project page.", app_name, MB_ICONERROR);
}

static void run_command(HWND owner, UINT id)
{
    if (id == RESTORE_ALL) {
        screens_restore();
    } else if (id == OPEN_URL) {
        open_project_page(owner);
    } else if (id == EXIT_APP) {
        DestroyWindow(owner);
    } else if (id >= FIRST_SCREEN && id < (UINT)(FIRST_SCREEN + screen_count)) {
        if (!screen_toggle((int)id - FIRST_SCREEN)) {
            screens_restore();
            MessageBoxW(owner, L"Could not create the black overlay.", app_name, MB_ICONERROR);
        }
    }
}

static void show_menu(HWND owner)
{
    HMENU menu = CreatePopupMenu();
    if (!menu)
        return;

    for (int i = 0; i < screen_count; ++i) {
        wchar_t key[24];
        wchar_t line[128];
        if (screen_count <= 2)
            StringCchCopyW(key, ARRAYSIZE(key), i == 0 ? L"Ctrl+[" : L"Ctrl+]");
        else
            StringCchPrintfW(key, ARRAYSIZE(key), L"Ctrl+Alt+%d", i + 1);
        StringCchPrintfW(line, ARRAYSIZE(line), L"Monitor %d  (%ls)\t%ls%ls", i + 1,
            screen_device(i), key, shortcuts[i] ? L"" : L" (unavailable)");
        UINT flags = MF_STRING | (screen_is_black(i) ? MF_CHECKED : MF_UNCHECKED);
        AppendMenuW(menu, flags, FIRST_SCREEN + (UINT)i, line);
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, RESTORE_ALL, restore_shortcut ?
        L"Restore all\tCtrl+\\" : L"Restore all\tCtrl+\\ (unavailable)");
    AppendMenuW(menu, MF_STRING, OPEN_URL, url_shortcut ?
        L"Open project page\tCtrl+Alt+F8" : L"Open project page\tCtrl+Alt+F8 (unavailable)");
    AppendMenuW(menu, MF_STRING, EXIT_APP, L"Exit");
    POINT point;
    if (GetCursorPos(&point)) {
        SetForegroundWindow(owner);
        UINT choice = (UINT)TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
            point.x, point.y, 0, owner, NULL);
        PostMessageW(owner, WM_NULL, 0, 0);
        run_command(owner, choice);
    }
    DestroyMenu(menu);
}

static LRESULT CALLBACK controller_proc(HWND owner, UINT msg, WPARAM wp, LPARAM lp)
{
    if (taskbar_created && msg == taskbar_created) {
        tray_icon(owner, NIM_ADD);
        return 0;
    }
    switch (msg) {
    case WM_HOTKEY:
        run_command(owner, (UINT)wp);
        return 0;
    case TRAY_EVENT:
        if (lp == WM_RBUTTONUP || lp == WM_LBUTTONUP || lp == NIN_KEYSELECT)
            show_menu(owner);
        return 0;
    case WM_DISPLAYCHANGE:
        refresh_displays(owner);
        return 0;
    case WM_DESTROY:
        screens_restore();
        remove_hotkeys(owner);
        if (restore_shortcut)
            UnregisterHotKey(owner, RESTORE_ALL);
        if (url_shortcut)
            UnregisterHotKey(owner, OPEN_URL);
        tray_icon(owner, NIM_DELETE);
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(owner, msg, wp, lp);
    }
}

static HWND create_controller(HINSTANCE instance)
{
    WNDCLASSW wc = {0};
    wc.hInstance = instance;
    wc.lpszClassName = L"OffMonitors.Controller";
    wc.lpfnWndProc = controller_proc;
    if (!RegisterClassW(&wc))
        return NULL;
    // A hidden top-level window receives shell and display-change broadcasts.
    return CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, app_name, WS_POPUP,
        0, 0, 0, 0, NULL, NULL, instance, NULL);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR args, int show)
{
    (void)previous;
    (void)args;
    (void)show;
    HANDLE singleton = CreateMutexW(NULL, FALSE, L"Local\\OffMonitors.Program");
    if (!singleton || GetLastError() == ERROR_ALREADY_EXISTS) {
        MessageBoxW(NULL, singleton ? L"OffMonitors is already running. Use its tray icon."
            : L"Could not start OffMonitors.", app_name, MB_ICONINFORMATION);
        if (singleton)
            CloseHandle(singleton);
        return 1;
    }

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    HWND owner = screens_init(instance) ? create_controller(instance) : NULL;
    if (!owner || !tray_icon(owner, NIM_ADD)) {
        if (owner)
            DestroyWindow(owner);
        MessageBoxW(NULL, L"Could not initialize the windows or notification icon.",
            app_name, MB_ICONERROR);
        CloseHandle(singleton);
        return 1;
    }
    restore_shortcut = RegisterHotKey(owner, RESTORE_ALL, MOD_CONTROL | MOD_NOREPEAT, VK_OEM_5);
    url_shortcut = RegisterHotKey(owner, OPEN_URL,
        MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, VK_F8);
    refresh_displays(owner);

    MSG msg;
    BOOL result;
    while ((result = GetMessageW(&msg, NULL, 0, 0)) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (result == -1)
        DestroyWindow(owner);
    CloseHandle(singleton);
    return result == -1 ? 1 : 0;
}