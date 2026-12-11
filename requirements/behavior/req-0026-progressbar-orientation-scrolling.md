# REQ-0026 — ProgressBar orientation and fill style

**Content type:** Project requirement  
**Status:** Proposed  
**Source:** Microsoft Common Controls 6.0 installed help, `vbproorientationproperty(progressbarcontrol).htm`; `vbproscrollingproperty.htm`

## Scope

This requirement applies to ProgressBar `Orientation` and `Scrolling` settings on supported Windows targets.

## Requirement

The WFC ProgressBar shall render horizontally when `Orientation` is 0 and vertically when it is 1, and shall render a segmented fill when `Scrolling` is 0 and a smooth fill when it is 1.

## Rationale

These enumerated settings define the control's two axes and two documented fill presentations.

## Verification

**Method:** Test

**References:** TC-0009 verifies the standalone Automation properties.
TC-0002 checks painted pixels after changing the runtime styles and size.
The [hosted layout fixture][reference] records the reference window style
for each combination of `Orientation` and `Scrolling`. A visual comparison
remains necessary before this requirement can be accepted.

The test shall render the control in each combination against the installed reference baseline and WFC and compare the result.

## Relationships

- **Derived from:** The installed `cmctl198.chm` documentation and the relevant
  Automation contract requirement in `REQ-0001` through `REQ-0009`
- **Depends on:** Reference environment record and the applicable control API contract
- **Conflicts with:** None known

## Tailoring

A documented platform difference may be accepted only through an approved
compatibility-scope or architecture decision that identifies its user impact.

## Implementation Record

Standalone COM stores and validates both settings. The WFC host painter
reads both styles during each paint and fills vertically from the bottom.
The [scaling fixture][scaling-reference] records pixel measurements for
normal and fullscreen WFC forms, including runtime style changes.

[reference]: ../../evidence/reference/6.00.8177-progressbar-layout.txt
[scaling-reference]: ../../evidence/reference/6.00.8177-progressbar-scaling.txt

