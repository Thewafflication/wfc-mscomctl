# wfc-mscomctl


## Current compatibility status

Version 0.6.10. In standalone COM, Slider clamps out-of-range values and
enforces the captured step rules. Slider and ProgressBar share their
named `Value` with the default property.
Standalone ProgressBar COM validates Orientation and Scrolling against the
hosted reference. TabStrip COM matches the archived VB6 defaults and rules for
four layout enumerations. TreeView COM matches the defaults and ranges
for `Style`, `LineStyle`, and `LabelEdit`. ListView COM validates `View`,
`Arrange`, `Appearance`, `BorderStyle`, and `LabelEdit`. Manual label
editing prevents clicks from starting an edit in ListView and TreeView.

The WFC ProgressBar host adapter scales the full `Single` range before
sending the native position. Fractional and large ranges keep their
proportion in normal and fullscreen modes. The host draws smooth or
segmented fill on both axes, including after `Orientation` or `Scrolling`
changes. The adapter is compiled into WFC when it builds with this revision.

Nine controls, 421 members and 118 events are listed in the
type table. WFC measured the scalar properties under Visual Basic 6 (741
answers of empty controls in its `control-probe` and the answers of filled
ones in `control-probe-6`) and gives the same value or error for each, run as
a program or through COM where COM has the rule. Not measured: drawing, most
event orders, and members that take or return objects.

See the [completion plan](COMPLETION-PLAN.md) for milestones, increments,
evidence and exit criteria; the [M1 evidence inventory](M1-EVIDENCE.md)
records current requirements, tests and open baseline questions. The plan is
proposed; unchecked work and reference behavior are not yet verified.

Windows Common Controls for WFC: the native replacement for `mscomctl.ocx` (library MSComctlLib).

- `src/mscomctl_tables.cpp` the member table of the control, generated from the type-library evidence by `scripts/New-UiControlTables.ps1` in WFC.
- `include/wfc/mscomctl/mscomctl.hpp` the accessor `wfc::ui::mscomctl_classes()`.
- `include/wfc/mscomctl/mscomctl.inc` the behaviour of the control: the
  properties, methods and events, compiled into the WFC evaluator, which
  includes it (`src/interpreter/forms.cpp`). It uses the evaluator's internal
  types, so it builds only inside WFC.
- `include/wfc/ocx/control_class.hpp` the table types, identical in every WFC
  control library (a WFC test checks the copies).
- `VERSION` the library version, stamped into `mscomctl.ocx`.

Target: `wfc_mscomctl` (static library, or `mscomctl.ocx` with `WFC_MSCOMCTL_SHARED=ON`;
the parent default is `WFC_OCX_SHARED`).

## Screenshots

![The WFC common controls example (`examples/common-controls`).](docs/images/common-controls.png)

The WFC common controls example (`examples/common-controls`), in the look of
the WFC games: a dark navy form with raised panels around the nine controls.
Run it with [WFC](https://github.com/Thewafflication/wfc):

```
wfc run examples/common-controls/gui-comctl.vbp --gui
```

The image is made with `wfc run ... --gui --screenshots <dir>` (test case
`TC-0023`, `tests/tc-0023-gui-comctl.ps1`).

### Linux (Wine)

![The Windows common controls of the library, running under Wine on Linux](docs/images/linux-controls.png)

The controls the library wraps (tab strip, toolbar, progress bar, slider, tree
view, list view, status bar), shown by `examples/wine/controls_demo.c` built
with Wine's `winegcc` and photographed in a virtual display by the CI job
(`scripts/linux_screenshot.sh`). The demo uses the same colors and layout as
the example above. The committed image is the one of the earlier plain demo
until the CI job's `linux-controls` artifact replaces it.

### Linux (Winelib)

![wfc-mscomctl built and tested on Linux x64 with Winelib](docs/images/linux-winelib-x64.png)

The CI session on Linux x64: the library is built with Wine's `wineg++` and its
test runs. The same session for [x86](docs/images/linux-winelib-x86.png) and
[arm64](docs/images/linux-winelib-arm64.png) (arm64 builds only; Wine hangs
there). These images are rendered from the real CI output by
`scripts/render_terminal.py`. They show the CTest names from before the
`TC-NNNN` identifiers (`TC-MP0010-mscomctl-tables`) until CI renders them
again.

### WebAssembly

![The wfc-mscomctl member table in a web page, compiled with Emscripten](docs/images/webassembly.png)

The member table compiled to WebAssembly and listed by a page
(`web/index.html`), captured in Chromium by `scripts/capture_web.py` in CI
(the committed image is a local Chromium render of the same page and table).

## Roadmap, compatibility and platforms

- [ROADMAP.md](ROADMAP.md): milestones from 0.6.x to Microsoft parity,
  including the platform and toolchain tracks.
- [COMPATIBILITY.md](COMPATIBILITY.md): how far the library matches the
  Microsoft component.
- [docs/WSP-ADOPTION.md](docs/WSP-ADOPTION.md): the WSP baseline the library
  follows (`wsp/` submodule).

| Platform | Status |
| --- | --- |
| Windows x86, x64, ARM64 (MSVC) | built and tested in CI, static and as a DLL |
| Linux x86, x64, ARM through Winelib | x64 and x86 build and test in CI; arm64 builds only (Wine hangs there); `cmake/winelib.cmake` |
| WebAssembly (Emscripten) | experimental CI job (member table) |
| WFC's own C++ compiler and library | planned; neither exists yet |

## Building on its own

```
git clone --recurse-submodules https://github.com/Thewafflication/wfc-mscomctl
cmake -S wfc-mscomctl -B out/build
cmake --build out/build --config Debug
ctest --test-dir out/build -C Debug
```

The test cases (`TC-NNNN`) and the requirements they verify are listed in
[tests/README.md](tests/README.md); `scripts/Invoke-Traceability.ps1` runs the
WSP traceability check.

Under Winelib: `-DCMAKE_TOOLCHAIN_FILE=cmake/winelib.cmake
-DWFC_WARNINGS_AS_ERRORS=OFF`. For WebAssembly use `emcmake cmake`.

## Version and target

The version is in `VERSION` and the Microsoft component it stands in for in
`TARGET`: **mscomctl** targets MSCOMCTL.OCX 6.1.98 (Visual Basic 6.0 SP6). The version stays
`0.<target major>.<target minor>` until the library matches the Microsoft one
functionally; then it takes the Microsoft version. Both are stamped into the
DLL's version resource (`FileVersion`, `Comments`).

## Registration with Windows

`regsvr32 mscomctl.ocx` (`/u` to remove) writes `Software\WFC\Libraries\mscomctl`
(version, target, path) and, for every control, a class under WFC's own ProgID and class id (`WFC.<Library>.<Class>`) with the DLL as in-process server. `WFC_REGISTER_SCOPE=user|machine` picks the registry
(default: the machine, the user when that is not writable). With `WFC_REGISTER_MICROSOFT_IDS=1` the controls are also served under the Microsoft ProgIDs and class ids; what was registered there before is saved and restored by `regsvr32 /u`. `DllGetClassObject` returns a class factory whose objects are late-bound (IDispatch)
controls built from the member table. They need no WFC evaluator: the collections, the range,
selection, sort and layout rules and the events come from the same headers the evaluator uses
(`src/com_behaviour.hpp`, `src/com_collections.hpp`, `src/com_input.hpp`). Members without a rule
there keep the value they are given, and the objects draw no window.

Each library is also a WPM package of its own (`wfc-mscomctl`), whose install script
copies the DLL to `lib\wfcmscomctl\<version>\<arch>` of the WFC installation and
registers it, so dynamically linked programs get an update by installing that
package alone.

Part of [WFC](https://github.com/Thewafflication/wfc), where it is mounted at
`lib/wfc-mscomctl`. Licence: GPL-3.0-or-later (see the WFC `LICENSE`).
