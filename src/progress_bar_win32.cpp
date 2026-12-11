// The host's progress window keeps its native range and position. Draw its
// client area using the current styles, which can be set after creation.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <commctrl.h>
#include <wfc/mscomctl/range.hpp>

namespace wfc::mscomctl {
namespace {

void paint_progress(HWND window, HDC dc) {
    RECT client{};
    if (!dc || !GetClientRect(window, &client)) {
        return;
    }
    FillRect(dc, &client, GetSysColorBrush(COLOR_3DFACE));
    InflateRect(&client, -1, -1);
    const LONG_PTR styles = GetWindowLongPtrW(window, GWL_STYLE);
    const bool vertical = (styles & PBS_VERTICAL) != 0;
    const LONG width = client.right - client.left;
    const LONG height = client.bottom - client.top;
    if (width <= 0 || height <= 0) {
        return;
    }

    const LONG length = vertical ? height : width;
    const auto position = std::clamp<LRESULT>(
        SendMessageW(window, PBM_GETPOS, 0, 0), 0, kProgressBarNativeMax);
    const LONG filled =
        MulDiv(length, static_cast<int>(position), kProgressBarNativeMax);
    const HBRUSH bar = GetSysColorBrush(COLOR_HIGHLIGHT);
    const auto draw = [&](LONG start, LONG end) {
        RECT segment = client;
        if (vertical) {
            segment.top = client.bottom - end;
            segment.bottom = client.bottom - start;
        } else {
            segment.left = client.left + start;
            segment.right = client.left + end;
        }
        FillRect(dc, &segment, bar);
    };
    if ((styles & PBS_SMOOTH) != 0) {
        draw(0, filled);
        return;
    }
    const LONG thickness = vertical ? width : height;
    const LONG chunk = std::max<LONG>(1, MulDiv(thickness, 2, 3));
    for (LONG start = 0; start < filled; start += chunk + 2) {
        draw(start, std::min(start + chunk, length));
    }
}

LRESULT CALLBACK progress_paint(HWND window, UINT message, WPARAM wparam,
                                LPARAM lparam, UINT_PTR id, DWORD_PTR) {
    switch (message) {
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            paint_progress(window, BeginPaint(window, &paint));
            EndPaint(window, &paint);
            return 0;
        }
        case WM_PRINTCLIENT:
            paint_progress(window, reinterpret_cast<HDC>(wparam));
            return 0;
        case WM_ERASEBKGND:
            return TRUE;
        case WM_NCDESTROY:
            RemoveWindowSubclass(window, progress_paint, id);
            break;
    }
    return DefSubclassProc(window, message, wparam, lparam);
}

}  // namespace

void update_progress_bar_paint(std::intptr_t handle) {
    const auto window = reinterpret_cast<HWND>(handle);
    if (window && SetWindowSubclass(window, progress_paint, 1, 0)) {
        InvalidateRect(window, nullptr, FALSE);
    }
}

}  // namespace wfc::mscomctl
