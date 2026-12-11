# REQ-0041 — ListView report presentation options

**Content type:** Project requirement  
**Status:** Proposed  
**Source:** Microsoft Common Controls 6.0 installed help, `vbprocheckboxesproperty.htm`; `vbprofullrowselectproperty.htm`; `vbprogridlinesproperty(listviewcontrol).htm`; `vbprohidecolumnheaders.htm`; `vbprohoverselectionproperty.htm`

## Scope

This requirement applies to ListView presentation and selection on supported Windows targets.

## Requirement

The WFC ListView shall honor checkbox visibility, full-row selection only in
Report view, gridline visibility only in Report view, column-header visibility,
and delayed selection when the pointer hovers over an item.

`HoverSelection` selects the item under the pointer after the hover time of
Windows and raises `ItemClick` as a click does; `HotTracking` highlights it at
once. `AllowColumnReorder` lets the user drag the column headers to another
place, which changes neither their `Index` nor the sub items, and
`FlatScrollBar` draws the scroll bars flat. All of them, `CheckBoxes`,
`GridLines` and `FullRowSelect` stay set in every `View` (measured extended
styles of the window of MSCOMCTL.OCX).

## Rationale

These settings are directly visible and govern common interaction patterns in
Report view.

## Verification

**Method:** Test

**References:** `TC-0014`, `TC-0017`, `TC-0021`

The test cases listed check WFC's behavior against the outcomes recorded in them. The VB6 reference probe that compares the installed control with WFC is still planned; until it runs, the requirement stays proposed.

## Relationships

- **Derived from:** Installed `cmctl198.chm` documentation and `REQ-0006`
- **Depends on:** Reference environment record and ListView API contract
- **Conflicts with:** None known

## Tailoring

A documented platform difference may be accepted only through an approved
compatibility-scope or architecture decision that identifies its user impact.

## Implementation Record

Implemented in `include/wfc/mscomctl/mscomctl.inc` and the Win32 host of WFC,
tested there by `TC-MP0004-win32-host`.
