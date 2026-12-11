// Checks the behaviour of the range model (wfc/mscomctl/range.hpp): the rules
// for Min, Max and Value of a ProgressBar and a Slider, and the position the
// user moves to.

#include <wfc/mscomctl/range.hpp>

#include <cstdio>
#include <limits>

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

}  // namespace

int main() {
    using wfc::mscomctl::RangeModel;
    check_progress_positions();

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
