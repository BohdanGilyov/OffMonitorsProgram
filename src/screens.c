#include "screens.h"

static const wchar_t overlay_class[] = L"OffMonitors.Overlay";
static MONITORINFOEXW screens[MAX_SCREENS];
static HWND overlays[MAX_SCREENS];
static int count;
static HINSTANCE app_instance;

void screens_restore(void)
{
    for (int i = 0; i < count; ++i) {
        if (overlays[i]) {
            DestroyWindow(overlays[i]);
            overlays[i] = NULL;
        }
    }
}

static LRESULT CALLBACK overlay_proc(HWND window, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_SETCURSOR:
        SetCursor(NULL);
        return TRUE;
    case WM_CLOSE:
        screens_restore();
        return 0;
    default:
        return DefWindowProcW(window, msg, wp, lp);
    }
}

BOOL screens_init(HINSTANCE instance)
{
    app_instance = instance;
    WNDCLASSW wc = {0};
    wc.hInstance = instance;
    wc.lpszClassName = overlay_class;
    wc.lpfnWndProc = overlay_proc;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    return RegisterClassW(&wc) != 0;
}

static BOOL comes_before(const MONITORINFOEXW *a, const MONITORINFOEXW *b)
{
    DWORD primary_a = a->dwFlags & MONITORINFOF_PRIMARY;
    DWORD primary_b = b->dwFlags & MONITORINFOF_PRIMARY;
    if (primary_a != primary_b)
        return primary_a != 0;
    if (a->rcMonitor.left != b->rcMonitor.left)
        return a->rcMonitor.left < b->rcMonitor.left;
    if (a->rcMonitor.top != b->rcMonitor.top)
        return a->rcMonitor.top < b->rcMonitor.top;
    return lstrcmpW(a->szDevice, b->szDevice) < 0;
}

static BOOL CALLBACK collect_screen(HMONITOR monitor, HDC dc, LPRECT rect, LPARAM data)
{
    (void)dc;
    (void)rect;
    (void)data;
    MONITORINFOEXW info = {0};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(monitor, (MONITORINFO *)&info))
        return FALSE;

    // Keep the first nine in desktop order even if Windows enumerates more.
    int pos = 0;
    while (pos < count && !comes_before(&info, &screens[pos]))
        ++pos;
    if (pos < MAX_SCREENS) {
        if (count < MAX_SCREENS)
            ++count;
        for (int i = count - 1; i > pos; --i)
            screens[i] = screens[i - 1];
        screens[pos] = info;
    }
    return TRUE;
}

int screens_refresh(void)
{
    screens_restore();
    count = 0;
    if (!EnumDisplayMonitors(NULL, NULL, collect_screen, 0))
        count = 0;
    return count;
}

BOOL screen_is_black(int index)
{
    return index >= 0 && index < count && overlays[index] != NULL;
}

const wchar_t *screen_device(int index)
{
    return index >= 0 && index < count ? screens[index].szDevice : L"";
}

BOOL screen_toggle(int index)
{
    if (index < 0 || index >= count)
        return FALSE;
    if (overlays[index]) {
        DestroyWindow(overlays[index]);
        overlays[index] = NULL;
        return TRUE;
    }

    RECT r = screens[index].rcMonitor;
    HWND overlay = CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
        overlay_class, L"OffMonitors overlay", WS_POPUP, r.left, r.top,
        r.right - r.left, r.bottom - r.top, NULL, NULL, app_instance, NULL);
    if (!overlay)
        return FALSE;
    if (!SetWindowPos(overlay, HWND_TOPMOST, r.left, r.top, r.right - r.left, r.bottom - r.top,
        SWP_NOACTIVATE | SWP_SHOWWINDOW)) {
        DestroyWindow(overlay);
        return FALSE;
    }
    overlays[index] = overlay;
    UpdateWindow(overlay);
    return TRUE;
}
