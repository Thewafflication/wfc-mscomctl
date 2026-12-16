// Checks the rules of an ImageList and an ImageCombo
// (wfc/mscomctl/images.hpp).

#include <wfc/mscomctl/images.hpp>

#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void expect(const bool condition, const char* what) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

}  // namespace

int main() {
    using namespace wfc::mscomctl;

    expect(check_image_removal(true) == Status::image_list_remove_bound &&
               check_image_removal(false) == Status::ok,
           "a bound list keeps its images");
    expect(error_number(Status::image_list_remove_bound) == 35615 &&
               std::string(error_message(Status::image_list_remove_bound)) ==
                   "Images cannot be removed from a bound ImageList",
           "the removal error");

    expect(image_size_settable(0) && !image_size_settable(1),
           "the size is set only while empty");
    expect(first_image_sets_size(1) && !first_image_sets_size(0) &&
               !first_image_sets_size(2),
           "only the first image sets the size");
    expect(image_pixels(2540) == 96 && image_pixels(0) == 0 &&
               image_pixels(1270) == 48,
           "himetric to pixels at 96 dpi");
    expect(overlay_arguments_ok(2) && !overlay_arguments_ok(1) &&
               !overlay_arguments_ok(3),
           "Overlay takes two images");

    ImagePixels below{2, 1, {0xFF00FFU, 0x0000FFU}, {true, true}};
    ImagePixels above{2, 1, {0xFF0000U, 0xFF00FFU}, {true, true}};
    apply_mask(below, 0xFF00FFU);
    apply_mask(above, 0xFF00FFU);
    expect(!below.opaque[0] && below.opaque[1], "the mask color is left out");
    const ImagePixels both = overlay_images(below, above, 0xFFFFFFU);
    expect(both.color == std::vector<std::uint32_t>{0xFF0000U, 0x0000FFU} &&
               both.opaque[0] && both.opaque[1],
           "the second image over the first");
    expect(overlay_images(below, below, 0xFFFFFFU).color[0] == 0xFFFFFFU,
           "BackColor where both are masked");
    expect(drawn_image(below, kDrawNormal, 0xFFFFFFU, 1U).opaque[0] &&
               drawn_image(below, kDrawNormal, 0xFFFFFFU, 1U).color[0] ==
                   0xFFFFFFU &&
               !drawn_image(below, kDrawTransparent, 0xFFFFFFU, 1U).opaque[0],
           "normal fills with BackColor, transparent does not");
    expect(draw_style_ok(0) && draw_style_ok(3) && !draw_style_ok(4) &&
               !draw_style_ok(-1),
           "the styles of Draw");
    // The dithers measured with MSCOMCTL.OCX at (2, 2) to (5, 3).
    std::string dither;
    for (const long style : {kDrawSelected, kDrawFocus}) {
        for (long y = 2; y < 4; ++y) {
            for (long x = 2; x < 6; ++x) {
                dither += highlighted_pixel(style, x, y) ? 'h' : '.';
            }
        }
    }
    expect(dither == "h.h..h.hhh.h.hhh", "the highlight of Draw");

    expect(same_text("Green", "GREEN") && same_text("", "") &&
               !same_text("Blu", "Blue"),
           "texts match without regard to case");
    const std::vector<std::string> texts{"Red", "green", "GREEN"};
    expect(item_with_text(texts, "Green") == std::optional<std::size_t>(1),
           "the first item with the text");
    expect(!item_with_text(texts, "gre").has_value() &&
               !item_with_text(texts, "").has_value(),
           "no item has the text");

    expect(selected_text("abcdef", 1, 3) == "bcd", "a selection");
    expect(selected_text("abcdef", 9, 4).empty(), "a start beyond the text");
    expect(selected_text("abcdef", 4, 9) == "ef", "a length beyond the text");
    expect(selected_text("abcdef", -2, -2).empty(), "negative values");
    expect(replace_selected("abcdef", 2, 2, "-") == "ab-ef", "replacing");
    expect(replace_selected("abcdef", 20, 0, "!") == "abcdef!",
           "inserting beyond the end appends");

    // The selection of an ImageCombo (measured, WFC's control-probe-6).
    const auto is = [](const wfc::mscomctl::TextRange range,
                       const std::size_t start, const std::size_t length) {
        return range.start == start && range.length == length;
    };
    expect(is(move_start({0, 0}, 1), 0, 0),
           "SelStart does not pass the end of the selection");
    expect(is(move_start({0, 4}, 3), 3, 1) && is(move_start({3, 1}, 0), 0, 4),
           "SelStart keeps the end of the selection");
    expect(is(move_start({1, 2}, -1), 3, 0) && is(move_start({1, 2}, 9), 3, 0),
           "a SelStart out of range goes to the end of the selection");
    expect(is(set_length({0, 0}, 3, 6), 0, 3) &&
               is(set_length({2, 1}, 9, 5), 2, 3) &&
               is(set_length({2, 1}, 0, 5), 2, 0),
           "SelLength stops at the end of the text");
    expect(is(set_length({2, 1}, -1, 5), 1, 1) &&
               is(set_length({0, 2}, -1, 5), 0, 5),
           "a negative SelLength selects backwards, or everything");

    if (failures == 0) {
        std::puts("images: ok");
    }
    return failures == 0 ? 0 : 1;
}
