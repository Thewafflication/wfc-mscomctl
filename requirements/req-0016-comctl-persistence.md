# REQ-0016 — Persisted MSComctlLib state in form files

**Content type:** Project requirement

**Status:** Accepted (first increment; implements the text part of WFC `REQ-0115` for the common controls)

## Statement

- **Loaded groups.** The `BeginProperty` groups VB6 writes for these controls
  in a `.frm` are read when the form loads: `Tabs` (`Tab1`...: `Caption`, `Key`,
  `Tag`, `ToolTipText`, `ImageIndex`), `Panels` (`Panel1`...: `Text`, `Key`,
  `Style`, `Alignment`, `Bevel`, `AutoSize`, `Object.Width`, `Object.MinWidth`,
  `ToolTipText`), `Buttons` (`Button1`... with the same entries as a `Button`, and
  `ButtonMenus` of `ButtonMenu1`...: `Text`, `Key`), `Images` (`ListImage1`...:
  `Key`, `Picture` from the `.frx` file; the first image sets the list size),
  `ColumnHeader(n)` (`Text`, `Key`, `Alignment`, `Object.Width`) and `ComboItems`.
  The first tab is selected. `Object.` prefixes are dropped; hidden entries
  (`_ExtentX`, `_Version`, `NumTabs`, ...) are ignored.
- **Stored form.** Measured by saving and loading the original controls through a
  property bag. Sizes are stored in himetric and read into twips: the `Width` and
  `MinWidth` of panels, buttons and column headers, `TabFixedWidth`,
  `TabFixedHeight`, `TabMinWidth`, `ButtonWidth`, `ButtonHeight` and the
  `Indentation` of a `TreeView`. `ImageKey` is the image when there is no
  `ImageIndex`. `ToolTips` is `ShowTips` of a `Toolbar`, `AllowReorder` is
  `AllowColumnReorder` and `ColHdrIcons` is `ColumnHeaderIcons` of a `ListView`,
  whose `SortOrder` and `TextBackground` are stored as Booleans. An enumeration of
  MSCOMCT2.OCX (`Format`, `StartOfWeek`, `Orientation`, `Arrows`) has its value in
  the low word. `MinDate` and `MaxDate` are serials, and `DateIsNull` makes `Value`
  Null.
- **Linked controls.** `ImageList`, `HotImageList`, `DisabledImageList`, `Icons`,
  `SmallIcons`, `ColHdrIcons` and `BuddyControl` hold the name of a control; the
  properties give that control once the form has loaded.
- **Binary state.** An `OleObjectBlob` entry (the MSCOMCTL stream that holds
  `TreeView` nodes and `ListView` items) is not read: the control starts with empty
  collections and `WFC0293` is written to the Immediate output.
- **`Object =` lines** naming the MSComctlLib library are accepted and need no
  registered type library.

## Known limits

`TreeView` nodes and `ListView` items have no page in the form designer, so a
form made there holds none (`NumItems = 0`). The binary stream of a control that
was filled in another way is not read. Writing
these groups back (the form-file writer round trip of WFC `REQ-0292`) covers the
parsed form block only.

## Verification

**Method:** Test

**References:** `TC-0016`

The corpus program that exercises it and the unit tests of the rules it uses are listed above; each test case specification states what is checked.

