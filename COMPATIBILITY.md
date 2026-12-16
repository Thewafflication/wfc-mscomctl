# wfc-mscomctl: compatibility with mscomctl.ocx

Target: **MSCOMCTL.OCX 6.1.98 (Visual Basic 6.0 SP6)**. Library version: **0.6.9** and the changes since.

Generated from the type library of MSCOMCTL.OCX 2.0 retained in the WFC evidence.

## Surface

| Class | Members | Events | Table | Behaviour |
| --- | ---: | ---: | --- | --- |
| TabStrip | 57 | 14 | listed | in the WFC evaluator |
| Toolbar | 51 | 15 | listed | in the WFC evaluator |
| StatusBar | 26 | 13 | listed | in the WFC evaluator |
| ProgressBar | 29 | 10 | listed | in the WFC evaluator |
| TreeView | 61 | 20 | listed | in the WFC evaluator |
| ListView | 90 | 19 | listed | in the WFC evaluator |
| ImageList | 16 | 0 | listed | in the WFC evaluator |
| Slider | 47 | 15 | listed | in the WFC evaluator |
| ImageCombo | 44 | 12 | listed | in the WFC evaluator |

9 class(es), 421 members and 118 events are in
the table. *Table* means the member exists with the Microsoft name, kind, type
and dispatch id. *Behaviour* is implemented by the WFC evaluator and covered by
its corpus and GUI tests (`TC-0001` to `TC-0024`, listed in
[tests/README.md](tests/README.md)); per-member behaviour
status is tracked in WFC until the behaviour moves into this library (see the
[roadmap](ROADMAP.md), 0.7).

The archived VB6 probe records Slider clamping `Value` to its bounds and
ProgressBar rejecting out-of-range values with error 380. Standalone COM
follows these rules and exposes the same state through the named and
default members. Slider's `SmallChange` and `LargeChange` defaults are
1 and 5. Both allow zero and reject a negative write with error 380.

Standalone TabStrip uses the captured Long defaults and allowed values for
`Style`, `TabWidthStyle`, `Placement` and `TabStyle` (REQ-0018, TC-0009).
Writes outside those ranges raise error 380.

## Measured behaviour

WFC asked MSCOMCTL.OCX 6.00.8177 under Visual Basic 6 and compares every
answer in its tests (`evidence/reference/control-probe` and `control-probe-6`
there):

- **Scalar properties** of the nine controls: 741 defaults, writes and errors.
  No known difference remains.
- **Run time read-only**: `ShowTips` of TabStrip, Toolbar and StatusBar and
  `HotTracking` of TabStrip raise 383.
- **ListView.SortKey** takes 0 and the index of an existing column header
  (else 380), follows its column when headers are removed, and becomes 0 with
  its own column.
- **ImageCombo**: `Text` clears the selection, an item selects its whole text,
  `SelText` leaves the caret behind the new text. `SelStart` moves only the
  start and cannot pass the end of the selection; a negative `SelLength`
  selects backwards.

The evaluator and the COM objects share these rules; `TC-0007`, `TC-0008`,
`TC-0009`, `TC-0015`, `TC-0021` and `TC-0022` check them.

## Registration

| Item | WFC | Microsoft |
| --- | --- | --- |
| ProgID and class id | `WFC.MSComctlLib.<Class>`, a fixed UUID per class | `MSComctlLib.<Class>`, the Microsoft class id |
| Selected by | the default | `WFC_REGISTER_MICROSOFT_IDS=1` (the previous server is saved and restored on unregister) |
| COM creation | `DllGetClassObject` returns a class factory for listed classes; objects are `IDispatch` controls with the collections and rules of `src/com_*.hpp` | n/a |

## Known gaps

- The scalar properties are measured (see *Measured behaviour*). Drawing, most
  event orders and the members that take or return objects are not.
- COM-created objects have no window of their own; a host forwards the user's
  input through `WfcInput` (`src/com_input.hpp`).

## How it is checked

- A C program (`tests/mscomctl_dll_test.c`, `TC-0009`) loads the DLL, checks its COM entry
  points and version resource, and registers and unregisters it.
- A table test (`tests/mscomctl_tables_test.cpp`, `TC-0001`) checks the classes and the
  member kinds.
- WFC compares the table with the type-library evidence
  (`TC-0024` for the generated tables) and runs its
  corpus programs against the controls.

## ProgressBar scaling

The [scaling capture](evidence/reference/6.00.8177-progressbar-scaling.txt)
measures the original's native positions and painted fill. It uses a
0-to-30,000 native range for both axes and fill styles. WFC now scales
the original `Single` values into that range before sending them to
the Windows control. TC-0002 checks the observed native positions.
An x64 WFC build with this library reached the expected positions and
painted both fill styles and axes in normal and fullscreen forms.
TC-0002 also checks painted pixels after changing styles on a live
window. Pixel-exact comparison across themes remains open.

The [hosted TreeView fixture](evidence/reference/treeview-layout.txt)
records the runtime defaults and bounds for Style, LineStyle and LabelEdit.
The [hosted ListView fixture](evidence/reference/listview-layout.txt)
records the default values and bounds for View, Arrange, Appearance,
BorderStyle and LabelEdit in MSCOMCTL.OCX 6.00.8177. TC-0009 tests the
layout options on both class IDs and checks that selecting manual
LabelEdit prevents a second click from starting an edit in both controls.
