# REQ-0018 — TabStrip layout behavior

**Content type:** Project requirement  
**Status:** Proposed  
**Source:** Microsoft Common Controls 6.0 installed help, `vbobjtabcontrol.htm`; `vbpromultirow.htm`; `vbprotabwidthstyle.htm`; `vbprotabstyleproperty.htm`

## Scope

This requirement applies to TabStrip style, client-area, row, and width behavior on supported Windows targets.

## Requirement

The WFC TabStrip shall reproduce the reference layout behavior for `Style`, `MultiRow`, `TabWidthStyle`, `TabFixedWidth`, `TabFixedHeight`, placement, and client-area measurements, including wrapping tabs when `MultiRow` is true and presenting an overflow spin control when it is false.

Standalone TabStrip COM exposes `Style`, `TabWidthStyle`, `Placement` and
`TabStyle` as Long properties, all defaulting to zero. The accepted values
are 0 through 2 for `Style` and `TabWidthStyle`, 0 through 3 for `Placement`
and 0 through 1 for `TabStyle`. An assignment outside these ranges raises
error 380 and preserves the previous value.

## Rationale

Existing forms depend on the control's calculated tab rows and client rectangle to position their page containers.

## Verification

**Method:** Test

**References:** `TC-0003`, `TC-0009`, `TC-0011`

TC-0009 checks standalone COM against the TabStrip property results in
WFC's `evidence/reference/control-probe/vb6-reference.txt`. Full native
layout comparisons remain open.

## Relationships

- **Derived from:** The installed `cmctl198.chm` documentation and the relevant
  Automation contract requirement in `REQ-0001` through `REQ-0009`
- **Depends on:** Reference environment record and the applicable control API contract
- **Conflicts with:** None known

## Tailoring

A documented platform difference may be accepted only through an approved
compatibility-scope or architecture decision that identifies its user impact.

## Implementation Record

The standalone enum properties are implemented in `src/com_behaviour.hpp`.

