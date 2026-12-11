// Checks the behaviour of the range model (wfc/mscomctl/range.hpp): the rules
// for Min, Max and Value of a ProgressBar and a Slider, and the position the
// user moves to.

#include <wfc/mscomctl/range.hpp>

#include <cstdio>
#include <limits>

#ifdef WFC_TEST_WIN32_PAINT
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <commctrl.h>
#endif

namespace {

int failures = 0;

void expect(const bool condition, const char* what) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

void check_progress_positions() {
    using wfc::mscomctl::kProgressBarNativeMax;
    using wfc::mscomctl::progress_bar_native_position;

    expect(progress_bar_native_position(0, 1, 0.24f) == 7199 &&
               progress_bar_native_position(0, 1, 0.25f) == 7500 &&
               progress_bar_native_position(0, 1, 0.5f) == 15000 &&
               progress_bar_native_position(0, 1, 0.75f) == 22500,
           "fractional positions match the native reference steps");
    expect(progress_bar_native_position(1.25f, 1.75f, 1.37f) == 7200 &&
               progress_bar_native_position(1.25f, 1.75f, 1.5f) == 15000,
           "a narrow range with a nonzero minimum does not collapse");
    expect(progress_bar_native_position(0, 1e10f, 5e9f) == 15000 &&
               progress_bar_native_position(1e10f, 10000004096.0f,
                                            10000002048.0f) == 15000,
           "a large range or large minimum does not overflow");
    constexpr float largest = std::numeric_limits<float>::max();
    expect(progress_bar_native_position(0, largest, largest / 2) == 15000 &&
               progress_bar_native_position(0, largest, largest) ==
                   kProgressBarNativeMax,
           "the full Single range retains its midpoint and upper end");
    expect(
        progress_bar_native_position(10, 20, 0) == 0 &&
            progress_bar_native_position(10, 20, 20) == kProgressBarNativeMax &&
            progress_bar_native_position(10, 20, 21) == kProgressBarNativeMax &&
            progress_bar_native_position(20, 20, 20) == 0 &&
            progress_bar_native_position(
                0, 20, std::numeric_limits<double>::quiet_NaN()) == 0,
        "endpoints and invalid saved values have bounded positions");
}

#ifdef WFC_TEST_WIN32_PAINT
void check_progress_paint() {
    const INITCOMMONCONTROLSEX classes{sizeof(classes), ICC_PROGRESS_CLASS};
    InitCommonControlsEx(&classes);
    const HWND bar =
        CreateWindowExW(0, PROGRESS_CLASSW, L"", WS_POPUP, 0, 0, 222, 22,
                        nullptr, nullptr, nullptr, nullptr);
    const HDC dc = CreateCompatibleDC(nullptr);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = 222;
    info.bmiHeader.biHeight = 222;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void* pixels = nullptr;
    const HBITMAP bitmap =
        dc ? CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0)
           : nullptr;
    if (bar && bitmap) {
        const HGDIOBJ previous = SelectObject(dc, bitmap);
        const auto render = [&] {
            wfc::mscomctl::update_progress_bar_paint(
                reinterpret_cast<std::intptr_t>(bar));
            SendMessageW(bar, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(dc),
                         PRF_CLIENT);
        };
        SendMessageW(bar, PBM_SETRANGE32, 0,
                     wfc::mscomctl::kProgressBarNativeMax);
        SendMessageW(bar, PBM_SETPOS, 15000, 0);
        const COLORREF filled = GetSysColor(COLOR_HIGHLIGHT);
        const COLORREF empty = GetSysColor(COLOR_3DFACE);
        RECT area{};
        GetClientRect(bar, &area);
        const int middle = area.bottom / 2;
        const int first_gap = 1 + MulDiv(area.bottom - 2, 2, 3);
        render();
        expect(GetPixel(dc, 1, middle) == filled &&
                   GetPixel(dc, first_gap, middle) == empty &&
                   GetPixel(dc, area.right / 2 + 16, middle) == empty,
               "segmented progress uses chunks along the horizontal axis");
        const auto styles = GetWindowLongPtrW(bar, GWL_STYLE);
        SetWindowLongPtrW(bar, GWL_STYLE, styles | PBS_SMOOTH);
        render();
        expect(GetPixel(dc, first_gap, middle) == filled &&
                   GetPixel(dc, area.right / 2 - 1, middle) == filled &&
                   GetPixel(dc, area.right / 2 + 1, middle) == empty,
               "switching to smooth progress fills the gaps");
        SetWindowLongPtrW(bar, GWL_STYLE, styles | PBS_VERTICAL | PBS_SMOOTH);
        SetWindowPos(bar, nullptr, 0, 0, 22, 222,
                     SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOZORDER);
        SendMessageW(bar, PBM_SETPOS, 22500, 0);
        render();
        GetClientRect(bar, &area);
        const int center = area.right / 2;
        expect(GetPixel(dc, center, area.bottom / 8) == empty &&
                   GetPixel(dc, center, area.bottom / 3) == filled &&
                   GetPixel(dc, center, area.bottom - 2) == filled,
               "resized vertical progress fills upward from the bottom");
        SelectObject(dc, previous);
    } else {
        expect(false, "create a native progress window and paint bitmap");
    }
    if (bitmap) {
        DeleteObject(bitmap);
    }
    if (dc) {
        DeleteDC(dc);
    }
    if (bar) {
        DestroyWindow(bar);
    }
}
#endif

}  // namespace

int main() {
    using wfc::mscomctl::RangeModel;
    check_progress_positions();
#ifdef WFC_TEST_WIN32_PAINT
    check_progress_paint();
#endif

    RangeModel model{0.0, 100.0, 0.0};
    auto outcome = model.set_value(40.0);
    expect(outcome.valid && outcome.changed && model.value() == 40.0,
           "Value inside the range");
    outcome = model.set_value(40.0);
    expect(outcome.valid && !outcome.changed, "the same Value is no change");
    outcome = model.set_value(100.5);
    expect(!outcome.valid && model.value() == 40.0, "Value above Max is 380");
    outcome = model.set_value(-0.5);
    expect(!outcome.valid && model.value() == 40.0, "Value below Min is 380");

    outcome = model.set_max(30.0);
    expect(outcome.valid && outcome.changed && model.value() == 30.0,
           "a narrower range brings Value inside");
    outcome = model.set_min(50.0);
    expect(!outcome.valid && model.min() == 0.0, "Min above Max is 380");
    outcome = model.set_max(-1.0);
    expect(!outcome.valid && model.max() == 30.0, "Max below Min is 380");
    outcome = model.set_min(30.0);
    expect(!outcome.valid && model.min() == 0.0, "Min equal to Max is 380");
    outcome = model.set_max(0.0);
    expect(!outcome.valid && model.max() == 30.0, "Max equal to Min is 380");
    outcome = model.set_min(10.0);
    expect(outcome.valid && !outcome.changed && model.value() == 30.0,
           "a wider range leaves Value");

    outcome = model.move_to(500.0);
    expect(outcome.valid && !outcome.changed && model.value() == 30.0,
           "a move stops at Max");
    outcome = model.move_to(0.0);
    expect(outcome.changed && model.value() == 10.0, "a move stops at Min");

    RangeModel slider{0.0, 10.0, 5.0, true};
    outcome = slider.set_value(99.0);
    expect(outcome.valid && outcome.changed && slider.value() == 10.0,
           "a Slider brings Value inside Max");
    outcome = slider.set_value(-1.0);
    expect(outcome.valid && slider.value() == 0.0,
           "a Slider brings Value inside Min");

    if (failures == 0) {
        std::puts("range model: ok");
    }
    return failures == 0 ? 0 : 1;
}
