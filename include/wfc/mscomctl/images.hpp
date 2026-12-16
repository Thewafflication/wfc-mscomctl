// The rules of an ImageList and of an ImageCombo, apart from any window,
// control or evaluator: what removing an image of a bound list does, the size
// the first image gives the list, Overlay, and the matching and selection of
// the text of a combo. Header only, with no dependency on the WFC evaluator or
// on Windows; the evaluator and the tests use it. Internal to the WFC
// libraries.

#ifndef WFC_MSCOMCTL_IMAGES_HPP
#define WFC_MSCOMCTL_IMAGES_HPP

#include <wfc/mscomctl/items.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace wfc::mscomctl {

// Remove and Clear on a ListImages collection whose list is bound to a control.
[[nodiscard]] constexpr Status check_image_removal(const bool bound) {
    return bound ? Status::image_list_remove_bound : Status::ok;
}

// ImageWidth and ImageHeight can be set only while the list holds no image.
[[nodiscard]] constexpr bool image_size_settable(const std::size_t count) {
    return count == 0U;
}

// The first image added gives the list its size.
[[nodiscard]] constexpr bool first_image_sets_size(const std::size_t count) {
    return count == 1U;
}

// A picture measures himetric (0.01 mm); the list measures pixels at 96 dpi.
[[nodiscard]] inline short image_pixels(const long himetric) {
    return static_cast<short>(
        std::lround(static_cast<double>(himetric) * 96.0 / 2540.0));
}

// Overlay(Index1, Index2) takes exactly two images.
[[nodiscard]] constexpr bool overlay_arguments_ok(const std::size_t count) {
    return count == 2U;
}

// The pixels of an image, row by row from the top: the color as 0x00BBGGRR
// and whether the pixel belongs to the image or is masked out.
struct ImagePixels {
    long width = 0;
    long height = 0;
    std::vector<std::uint32_t> color;
    std::vector<bool> opaque;
};

// MaskColor (of a list with UseMaskColor) takes its pixels out of the image.
inline void apply_mask(ImagePixels& image, const std::uint32_t mask) {
    for (std::size_t i = 0; i < image.color.size(); ++i) {
        if (image.color[i] == mask) {
            image.opaque[i] = false;
        }
    }
}

// Overlay: the second image over the first; what neither covers has the
// BackColor of the list. Measured with MSCOMCTL.OCX, which with a BackColor
// other than white that was set after an image draws the second one opaque
// (not copied).
[[nodiscard]] inline ImagePixels overlay_images(const ImagePixels& first,
                                                const ImagePixels& second,
                                                const std::uint32_t back) {
    ImagePixels result = first;
    for (std::size_t i = 0; i < result.color.size(); ++i) {
        if (i < second.color.size() && second.opaque[i]) {
            result.color[i] = second.color[i];
        } else if (!first.opaque[i]) {
            result.color[i] = back;
        }
        result.opaque[i] = true;
    }
    return result;
}

// The styles of ListImage.Draw (ImageDrawConstants).
constexpr long kDrawNormal = 0;
constexpr long kDrawTransparent = 1;
constexpr long kDrawSelected = 2;
constexpr long kDrawFocus = 3;

[[nodiscard]] constexpr bool draw_style_ok(const long style) {
    return style >= kDrawNormal && style <= kDrawFocus;
}

// Whether the pixel of an image has the highlight color: every other one of
// a selected image, three of four with the focus.
[[nodiscard]] constexpr bool highlighted_pixel(const long style, const long x,
                                               const long y) {
    if (style == kDrawSelected) {
        return (x + y) % 2 == 0;
    }
    return style == kDrawFocus && x % 4 != (y % 2 == 0 ? 0 : 2);
}

// The image as Draw puts it on a device context: the pixels left transparent
// are not drawn.
[[nodiscard]] inline ImagePixels drawn_image(const ImagePixels& image,
                                             const long style,
                                             const std::uint32_t back,
                                             const std::uint32_t highlight) {
    ImagePixels result = image;
    for (std::size_t i = 0; i < result.color.size(); ++i) {
        const long x = static_cast<long>(i) % image.width;
        const long y = static_cast<long>(i) / image.width;
        if (!image.opaque[i]) {
            result.color[i] = back;
            result.opaque[i] = style != kDrawTransparent;
        } else if (highlighted_pixel(style, x, y)) {
            result.color[i] = highlight;
        }
    }
    return result;
}

// The text of the combo and the text of an item are the same without regard
// to case (ASCII), including two empty texts.
[[nodiscard]] inline bool same_text(const std::string_view left,
                                    const std::string_view right) {
    return !text_before(left, right) && !text_before(right, left);
}

// Setting the Text of an ImageCombo selects the first item that has exactly
// that text; none otherwise.
[[nodiscard]] inline std::optional<std::size_t> item_with_text(
    const std::vector<std::string>& texts, const std::string_view text) {
    for (std::size_t i = 0; i < texts.size(); ++i) {
        if (same_text(texts[i], text)) {
            return i;
        }
    }
    return std::nullopt;
}

// The selected part of the text, from SelStart and SelLength (which may lie
// beyond the text or be negative, as they are stored unchecked).
struct TextRange {
    std::size_t start = 0;
    std::size_t length = 0;
};

[[nodiscard]] inline TextRange selected_range(const std::size_t text_size,
                                              const double sel_start,
                                              const double sel_length) {
    TextRange range;
    range.start =
        std::min(static_cast<std::size_t>(std::max(0.0, sel_start)), text_size);
    range.length = std::min(static_cast<std::size_t>(std::max(0.0, sel_length)),
                            text_size - range.start);
    return range;
}

[[nodiscard]] inline std::string selected_text(const std::string_view text,
                                               const double sel_start,
                                               const double sel_length) {
    const auto range = selected_range(text.size(), sel_start, sel_length);
    return std::string(text.substr(range.start, range.length));
}

// The selection of the edit field, as MSCOMCTL.OCX keeps it (measured with
// Visual Basic 6, WFC's control-probe-6): always inside the text.

// SelStart = wanted moves only the start: the end of the selection stays, and
// the start cannot pass it. A negative start goes to the end too.
[[nodiscard]] constexpr TextRange move_start(const TextRange range,
                                             const long wanted) {
    const std::size_t end = range.start + range.length;
    const std::size_t start =
        wanted < 0 ? end : std::min(static_cast<std::size_t>(wanted), end);
    return {start, end - start};
}

// SelLength = wanted. A negative length selects backwards from the start, and
// one that ends before the text selects to its end, as EM_SETSEL does.
[[nodiscard]] constexpr TextRange set_length(const TextRange range,
                                             const long wanted,
                                             const std::size_t text_size) {
    const long long target = static_cast<long long>(range.start) + wanted;
    const std::size_t end =
        target < 0 ? text_size
                   : std::min(static_cast<std::size_t>(target), text_size);
    return {std::min(range.start, end),
            std::max(range.start, end) - std::min(range.start, end)};
}

// SelText = inserted: replaces the selected part.
[[nodiscard]] inline std::string replace_selected(
    const std::string_view text, const double sel_start,
    const double sel_length, const std::string_view inserted) {
    const auto range = selected_range(text.size(), sel_start, sel_length);
    std::string result(text.substr(0, range.start));
    result += inserted;
    result += text.substr(range.start + range.length);
    return result;
}

}  // namespace wfc::mscomctl

#endif  // WFC_MSCOMCTL_IMAGES_HPP
