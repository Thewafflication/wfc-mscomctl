# REQ-0036 — ImageList rendering and composition

**Content type:** Project requirement  
**Status:** Proposed  
**Source:** Microsoft Common Controls 6.0 installed help, `vbmthdraw.htm`; `vbmthextracticon.htm`; `vbmthoverlay.htm`

## Scope

This requirement applies to drawing, extracting, and overlaying ImageList images on supported Windows targets.

## Requirement

The WFC ImageList shall draw images in normal, mask-transparent, selected, and focus styles; extract a usable icon from an image; and overlay two index- or key-selected images using `MaskColor` for transparency and return the composite picture.

## Rationale

These operations are the observable output behaviors beyond using the control as an image repository.

## Verification

**Method:** Test

**References:** `TC-0008`, `TC-0017`, `TC-0022`

The expected outcomes were measured with the installed MSCOMCTL.OCX: the pixels that `Draw`, `Overlay` and `ExtractIcon` give for two 8 by 8 bitmaps, and the place `Draw` takes for `x` and `y` in a VB6 program. `TC-0008` checks the rules; corpus 278 of WFC checks every pixel through a device context.

## Relationships

- **Derived from:** The installed `cmctl198.chm` documentation and the relevant
  Automation contract requirement in `REQ-0001` through `REQ-0009`
- **Depends on:** Reference environment record and the applicable control API contract
- **Conflicts with:** None known

## Tailoring

A documented platform difference may be accepted only through an approved
compatibility-scope or architecture decision that identifies its user impact.

## Implementation Record

Implemented in `include/wfc/mscomctl/images.hpp` (the rules) and
`mscomctl.inc`:

- `MaskColor` takes its pixels out of a bitmap when `UseMaskColor` is set; an
  icon has its own mask.
- `Draw(hDC, [x], [y], [Style])` puts the image at `x`, `y`, which are in the
  `ScaleMode` of the form. `imlNormal` fills what is masked out with
  `BackColor`; `imlTransparent` leaves it alone. `imlSelected` gives every
  other pixel of the image the highlight color, `imlFocus` three of four.
  Another style raises 380.
- `Overlay(Key1, Key2)` gives a bitmap with the second image over the first
  and `BackColor` where both are masked out.
- `ExtractIcon` gives an icon with the mask of the image.

Differences: the original draws the second image of `Overlay` without its
mask when a `BackColor` that is not white was set after the images were added,
and it keeps the mask of the images that were added before `UseMaskColor` was
turned off. Off Windows, `Draw` does nothing, and `Overlay` gives the first
image.

