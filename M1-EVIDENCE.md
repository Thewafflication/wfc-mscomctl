# wfc-mscomctl: M1 evidence inventory

**Status:** In progress; source and documentation review, 2026-12-03.

## Scope and evidence

The target label is MSCOMCTL.OCX 6.1.98. The installed x86 binary
behind the baseline reports file and product version 6.00.8177 with
SHA-256 `A018A023D59BB76AEF0B4DD6FF40AA16FD0783927972A9492B26A5E5D0433696`.
The MSComctlLib 2.0 library ID is
`{831FDD16-0C5C-11D2-A9FC-0000F8754DA1}`. The file version and target
label are recorded separately.

The table regenerated from WFC's
`evidence/reference/mscomctl-2.0-type-library.json` matches
`src/mscomctl_tables.cpp` apart from the source path comment. All nine
Microsoft ProgID and CLSID pairs in `src/registration.cpp` also match
the capture. The DLL test and WFC table check exercise both boundaries.

## Hosting baseline

The capture supplies each member and event signature. The examples
below identify WFC model or evaluator cases and the main behavior
implemented by the standalone COM factory.

| Control | API requirement | Member rows / events | WFC model or evaluator | Standalone COM |
| --- | --- | ---: | --- | --- |
| TabStrip | REQ-0001 | 57 / 14 | TC-0003, TC-0011, TC-0018 | Tabs and selection |
| Toolbar | REQ-0002 | 51 / 15 | TC-0005, TC-0012, TC-0019 | Buttons |
| StatusBar | REQ-0003 | 26 / 13 | TC-0011, TC-0018 | Panels |
| ProgressBar | REQ-0004 | 29 / 10 | TC-0002, TC-0010 | Range and value |
| TreeView | REQ-0005 | 61 / 20 | TC-0006, TC-0013, TC-0020 | Nodes |
| ListView | REQ-0006 | 90 / 19 | TC-0007, TC-0014, TC-0021 | Items and columns |
| ImageList | REQ-0007 | 16 / 0 | TC-0008, TC-0010, TC-0022 | ListImages |
| Slider | REQ-0008 | 47 / 15 | TC-0002, TC-0010 | Range and value |
| ImageCombo | REQ-0009 | 44 / 12 | TC-0008, TC-0015, TC-0022 | ComboItems |

- TC-0009 exercises standalone COM. TC-0001 and TC-0024 cover the
  structure and reference capture. See the [test index](tests/README.md).
- TC-0016 covers persisted WFC form values. REQ-0022 and TC-0012 track
  Toolbar state persistence. Binary persistence needs its own comparison.
- ImageList drawing and overlays (REQ-0036) give the pixels measured with
  the original control (TC-0008 and corpus 278 of WFC).
- ProgressBar orientation and fill (REQ-0026) and ListView hover
  (REQ-0041) need focused compatibility evidence. Foreign hosting and
  per-event ordering remain open.

The [ProgressBar host fixture][progress-reference] records the reference
layout enumerations and the native window style for all four settings.
TC-0009 verifies the corresponding standalone Automation writes.

[progress-reference]: evidence/reference/6.00.8177-progressbar-layout.txt

## Archived property evidence

The ProgressBar and Slider sections of WFC's
`evidence/reference/control-probe/vb6-reference.txt` record the different
out-of-range `Value` behavior and the Slider step rules. TC-0009 now
checks those outcomes through the standalone COM factory. The default
member IDs come from the captured type library.

The TabStrip section of the same capture records the Long defaults and
ranges of `Style`, `TabWidthStyle`, `Placement` and `TabStyle`. TC-0009
checks those values and the error 380 boundaries through standalone COM.
Rendering and other layout behavior remain open in REQ-0018.

## Requirement inventory

This list identifies existing records, not a claim of reference parity.
Test IDs are those named in each record; consult its verification section
for scope and the test index for actual execution paths.

| Requirement | Subject | Test IDs named in record |
| --- | --- | --- |
| [REQ-0017](requirements/behavior/req-0017-tabstrip-collection-selection.md) | TabStrip collection and selection | TC-0004, TC-0011, TC-0018 |
| [REQ-0018](requirements/behavior/req-0018-tabstrip-layout.md) | TabStrip layout behavior | TC-0003, TC-0009, TC-0011 |
| [REQ-0019](requirements/behavior/req-0019-tabstrip-before-click.md) | TabStrip pre-selection cancellation | TC-0011, TC-0017 |
| [REQ-0020](requirements/behavior/req-0020-toolbar-buttons.md) | Toolbar button behavior | TC-0003, TC-0005, TC-0012, TC-0019 |
| [REQ-0021](requirements/behavior/req-0021-toolbar-customization.md) | Toolbar customization | TC-0017 |
| [REQ-0022](requirements/behavior/req-0022-toolbar-persistence.md) | Toolbar state persistence | TC-0005, TC-0012, TC-0017, TC-0019 |
| [REQ-0023](requirements/behavior/req-0023-statusbar-panels.md) | StatusBar panel model | TC-0011, TC-0016, TC-0017, TC-0018 |
| [REQ-0024](requirements/behavior/req-0024-statusbar-modes.md) | StatusBar normal and simple modes | TC-0011 |
| [REQ-0025](requirements/behavior/req-0025-progressbar-range.md) | ProgressBar range and rendering | TC-0002, TC-0009, TC-0010 |
| [REQ-0026](requirements/behavior/req-0026-progressbar-orientation-scrolling.md) | ProgressBar orientation and fill style | Not identified |
| [REQ-0027](requirements/behavior/req-0027-treeview-hierarchy.md) | TreeView hierarchy management | TC-0006, TC-0013, TC-0020 |
| [REQ-0028](requirements/behavior/req-0028-treeview-keyboard.md) | TreeView keyboard navigation | TC-0006, TC-0013, TC-0020 |
| [REQ-0029](requirements/behavior/req-0029-treeview-label-edit.md) | TreeView label editing | TC-0006, TC-0013, TC-0017, TC-0020 |
| [REQ-0030](requirements/behavior/req-0030-treeview-spatial-query.md) | TreeView visibility and hit testing | TC-0006, TC-0013, TC-0020 |
| [REQ-0031](requirements/behavior/req-0031-listview-views.md) | ListView view modes | TC-0007, TC-0021 |
| [REQ-0032](requirements/behavior/req-0032-listview-object-model.md) | ListView item and column model | TC-0014, TC-0021 |
| [REQ-0033](requirements/behavior/req-0033-listview-search-sort.md) | ListView searching and sorting | TC-0007, TC-0014, TC-0021 |
| [REQ-0034](requirements/behavior/req-0034-listview-edit-presentation.md) | ListView label editing | TC-0007, TC-0014, TC-0017, TC-0021 |
| [REQ-0035](requirements/behavior/req-0035-imagelist-collection-binding.md) | ImageList collection and binding | TC-0008, TC-0010, TC-0017, TC-0018, TC-0022 |
| [REQ-0036](requirements/behavior/req-0036-imagelist-render-composition.md) | ImageList rendering and composition | TC-0008, TC-0017, TC-0022 |
| [REQ-0037](requirements/behavior/req-0037-slider-range-selection.md) | Slider value and selection range | TC-0002, TC-0010, TC-0017 |
| [REQ-0038](requirements/behavior/req-0038-slider-input-events.md) | Slider input and event timing | TC-0010, TC-0017 |
| [REQ-0039](requirements/behavior/req-0039-slider-ticks-orientation.md) | Slider ticks and orientation | TC-0010, TC-0017 |
| [REQ-0040](requirements/behavior/req-0040-imagecombo-items.md) | ImageCombo collection insertion | TC-0008, TC-0015, TC-0022 |
| [REQ-0041](requirements/behavior/req-0041-listview-report-presentation.md) | ListView report presentation options | TC-0014, TC-0017, TC-0021 |
| [REQ-0042](requirements/behavior/req-0042-imagecombo-item-presentation.md) | ImageCombo item presentation | TC-0015, TC-0022 |
| [REQ-0043](requirements/behavior/req-0043-imagecombo-locking.md) | ImageCombo editing lock | TC-0015 |
| [REQ-0001](requirements/req-0001-tabstrip-api-contract.md) | TabStrip Automation API contract | TC-0001, TC-0024 |
| [REQ-0002](requirements/req-0002-toolbar-api-contract.md) | Toolbar Automation API contract | TC-0001, TC-0024 |
| [REQ-0003](requirements/req-0003-statusbar-api-contract.md) | StatusBar Automation API contract | TC-0001, TC-0024 |
| [REQ-0004](requirements/req-0004-progressbar-api-contract.md) | ProgressBar Automation API contract | TC-0001, TC-0024 |
| [REQ-0005](requirements/req-0005-treeview-api-contract.md) | TreeView Automation API contract | TC-0001, TC-0024 |
| [REQ-0006](requirements/req-0006-listview-api-contract.md) | ListView Automation API contract | TC-0001, TC-0024 |
| [REQ-0007](requirements/req-0007-imagelist-api-contract.md) | ImageList Automation API contract | TC-0001, TC-0024 |
| [REQ-0008](requirements/req-0008-slider-api-contract.md) | Slider Automation API contract | TC-0001, TC-0024 |
| [REQ-0009](requirements/req-0009-imagecombo-api-contract.md) | ImageCombo Automation API contract | TC-0001, TC-0024 |
| [REQ-0010](requirements/req-0010-comctl-object-model.md) | MSComctlLib collections, value objects and the native controls | TC-0002, TC-0004, TC-0008, TC-0010, TC-0023 |
| [REQ-0011](requirements/req-0011-comctl-tabstrip-statusbar.md) | TabStrip and StatusBar behavior in WFC | TC-0003, TC-0004, TC-0011, TC-0018 |
| [REQ-0012](requirements/req-0012-comctl-toolbar.md) | Toolbar behavior in WFC | TC-0005, TC-0012, TC-0019 |
| [REQ-0013](requirements/req-0013-comctl-treeview.md) | TreeView behavior in WFC | TC-0006, TC-0013, TC-0020 |
| [REQ-0014](requirements/req-0014-comctl-listview.md) | ListView behavior in WFC | TC-0007, TC-0014, TC-0021 |
| [REQ-0015](requirements/req-0015-comctl-imagecombo.md) | ImageCombo behavior in WFC | TC-0008, TC-0015, TC-0022 |
| [REQ-0016](requirements/req-0016-comctl-persistence.md) | Persisted MSComctlLib state in form files | TC-0016 |

## Remaining M1 work

Complete the member-level and behavior-level matrix, identify reference
fixtures and environment details, and resolve scope decisions in the
[completion plan](COMPLETION-PLAN.md). A test ID in this inventory identifies
an existing test; it does not imply that all associated behavior is verified.
