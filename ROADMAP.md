# wfc-mscomctl roadmap

**Planning update (2026-12-03):** The proposed
[completion plan](COMPLETION-PLAN.md) controls the next milestones and
increments. The older tracks and checklists below are historical context;
verify their version and status claims against current evidence.


Library: **Windows Common Controls** (`mscomctl.ocx`), the WFC replacement for `mscomctl.ocx`.
Current version **0.6.10**, targeting **MSCOMCTL.OCX 6.1.98 (Visual Basic 6.0 SP6)**.

The version stays `0.<target major>.<target minor>` until the library matches
the Microsoft one functionally; then it takes the Microsoft version. A checked
item is present, tested and passing in CI; an unchecked one is planned.

## Tracks

| Track | Goal |
| --- | --- |
| Microsoft compatibility | the member table and the behaviour match the Microsoft component; measured in [COMPATIBILITY.md](COMPATIBILITY.md) |
| Packaging | a WPM package of its own, registered with Windows |
| Platforms | Windows x86, x64 and ARM64; Linux (x86, x64, ARM) through Winelib; WebAssembly |
| Toolchain | built with WFC's own C++ compiler and C++ library |
| WSP | the WSP baseline: requirements, style, hardening, traceability |

## 0.6.x: where it is

- [x] Version and target stamped into the DLL resource (0.6.2).
- [x] `DllRegisterServer` and `DllUnregisterServer` (WFC ProgIDs and class ids;
      the Microsoft ids on request).
- [x] A C program tests the DLL (exports, version, registration round trip).
- [x] Standalone build (tested locally on x64).
- [x] CI on Windows x86, x64 and ARM64, static and as a DLL.
- [x] WSP baseline as a submodule, WSP hardening flags in the build.
- [ ] Screenshots and an example program in the README (done for the
      controls; see below).

## 0.7: the library creates its own controls

- [x] `DllGetClassObject` returns a class factory; its objects are
      late-bound (IDispatch) controls built from the member table,
      without the WFC evaluator (`include/wfc/ocx/class_factory.hpp`):
      rules that moved into the library (below) apply to both; members
      without one keep their value.
- [ ] The behaviour moves out of the evaluator (`include/wfc/mscomctl/mscomctl.inc`)
      into the library.
  - [x] ProgressBar and Slider: `range.hpp` holds the rules (ordered range,
        Value inside it or error 380, the position the user moves to). The
        evaluator and the COM objects both use it (`src/com_behaviour.hpp`;
        a Slider raises `Change`). Tested by `range_test` and, through COM,
        by `mscomctl_dll_test`.
  - [x] TabStrip and Toolbar layout: `layout.hpp` holds the sizes and rows
        of tabs and buttons and the rule for a group of buttons; the
        evaluator builds the item specs and calls it. Tested by
        `layout_test`.
  - [x] Keys, indexes and the collection errors of every control:
        `items.hpp` (ADR-0010 step 1). Tested by `items_test`.
  - [x] Tab selection, the panel limit and the bound ImageList rule
        (ADR-0010 step 2), pinned by corpus 222.
  - [x] Toolbar button rules (styles, values, presses, drop-down,
        SaveToolbar text): `toolbar.hpp` (ADR-0010 step 3), pinned by
        corpus 223 and tested by `toolbar_test`.
  - [x] TreeView rules (node placement, sort, paths, rows, hit test, keys,
        SingleSel, label edit): `tree.hpp` (ADR-0010 step 4), pinned by
        corpus 224 and tested by `tree_test`.
  - [x] ListView rules (views, positions, hit test, sort, FindItem,
        SubItems, selection) and the label-edit rules: `list.hpp`,
        `labeledit.hpp` (ADR-0010 step 5), pinned by corpus 225 and tested
        by `list_test`.
  - [x] ImageList and ImageCombo rules (bound-list removal, list size,
        Overlay, combo text matching and selection): `images.hpp`
        (ADR-0010 step 6), pinned by corpus 226 and tested by
        `images_test`.
  - [x] COM collections of TabStrip, StatusBar and Toolbar (`Tabs`,
        `Panels`, `Buttons`: Add, Remove, Clear, Count, Item, For Each,
        SelectedItem), `src/com_collections.hpp` (ADR-0010 step 7, first
        part).
  - [x] COM collections of ListView (`ListItems`, `ColumnHeaders`),
        ImageList (`ListImages`) and ImageCombo (`ComboItems`,
        SelectedItem).
  - [x] COM `Nodes` of the TreeView (Relative and Relationship, the
        links of a node, FullPath, Remove with the descendants).
  - [x] The events of a selection made by the program (BeforeClick,
        Click, Change), `ListSubItems`, `SubItems`, `ButtonMenus`, the
        binding of an ImageList and its size, node sorting,
        `PathSeparator` and the Text of an ImageCombo through COM.
  - [x] The input of the user for a COM client (`WfcInput`: clicks,
        selection, check boxes, expand and collapse, keys, label edits,
        buttons, panels) with its events, `src/com_input.hpp`.
  - [x] Key and mouse events of a COM control: the host forwards them
        through `WfcInput` (`keydown`, `keypress`, `keyup`, `mousedown`,
        `mousemove`, `mouseup`), which raises KeyDown, KeyPress, KeyUp,
        MouseDown, MouseMove and MouseUp with the arguments of
        MSCOMCTL.OCX. A KeyCode or KeyAscii the program changes is not
        returned to the host.
  - [x] The `ToolTipText` of buttons, tabs and panels and `ShowTips` reach
        the window host (the snapshot of `mscomctl.inc`).
  - [x] The rules measured with Visual Basic 6 on filled controls: SortKey
        and its column header, the selection of an ImageCombo, and the
        properties that a program cannot set (383).
- [x] A C test creates the control through COM and calls a few members
      (`wfc_check_create` in `tests/dll_check.h`).

## 0.8: Microsoft ids verified

- [ ] Every class id and ProgID checked against a machine with the Microsoft
      component installed.
- [ ] Registration over the Microsoft ids restores what was there (tested for
      `mscomctl` against the real component).
- [ ] A program built against the Microsoft type library loads this library.

## 0.9: behaviour parity

- [ ] Every member of [COMPATIBILITY.md](COMPATIBILITY.md) marked *done* or
      *not applicable*, each with a test.
- [ ] Differences from the Microsoft behaviour documented.

## 1.0: Microsoft parity

- [ ] Version takes the Microsoft version number.
- [ ] Signed release, WPM package and release notes.

## Platform track

- [x] Windows x86, x64, ARM64 (MSVC) passing in CI.
- [ ] Linux x86, x64 and ARM through Winelib (`cmake/winelib.cmake`): x64 and x86
      build and pass in CI; arm64 builds, but Wine 9 hangs when it runs the
      tests, so they are not run there yet.
- [ ] WebAssembly with Emscripten: the member table and its test (`emcmake cmake`); the browser host follows once the behaviour is out of the evaluator.
- [ ] A browser demo of the example program.

## Toolchain track

- [ ] Build with WFC's own C++ compiler and C++ library. Blocked: neither
      exists yet. Until then the library builds with MSVC, and with GCC or
      Clang through Winelib and Emscripten.

## WSP track

- [x] WSP 1.4.0 as a submodule (`wsp/`), adoption record in
      [docs/WSP-ADOPTION.md](docs/WSP-ADOPTION.md).
- [x] WSP hardening flags (WSP-SEC-0015) in the standalone build.
- [x] 80-column source style (WSP-STYLE-0001), clang-format, gersemi and the
      lint stage (`scripts/Invoke-Lint.ps1`, `.pre-commit-config.yaml`).
- [ ] The lint stage in CI.
- [x] The requirements are here (`requirements/`, `REQ-NNNN` in the
      library's own namespace) with their test cases (`tests/`, `TC-NNNN`,
      a specification and a runner each); WFC runs the corpus cases.
- [x] A traceability check (`scripts/Invoke-Traceability.ps1`, from
      `wsp/tools/Test-Traceability.ps1`); one requirement, `REQ-0026`
      (ProgressBar orientation and scrolling), still has no test case.
- [ ] The traceability check in CI and in the commit gate (needs a test
      case for `REQ-0026`).
- [ ] Windows code signing and the version resource review.
