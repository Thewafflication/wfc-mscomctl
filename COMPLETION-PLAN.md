# wfc-mscomctl: compatibility completion plan

**Status:** Proposed; baseline 2026-12-03. **Version:** 0.6.10.

**Reference target:** MSCOMCTL.OCX 6.1.98.

## Baseline and scope

Nine controls, 421 members and 118 events are listed in the type table.
Existing tests cover the library and WFC integration. The scalar properties
are measured under Visual Basic 6; drawing and most event orders are not. The
results, the standalone factory and its limits are recorded in
COMPATIBILITY.md.

This plan defines proposed work, not a claim that compatibility has been
measured. Scope changes and variances require the relevant owner decision.
The library version and release schedule are not changed by this plan.

## Milestones and increments

Complete increments in order within a milestone; milestones may overlap when
their dependencies and files permit. Each increment produces a reviewable
change with requirements, tests and evidence updated together.

### M1: Surface and baseline

- [x] **M1.1** Verify factory behavior and reconcile the registration and
  compatibility records.
- [ ] **M1.2** Map the nine controls, members, events, persistence and hosting
  paths to tests and requirements.
- [x] **M1.3** Record unknowns and preserve versioned reference identity and
  evidence.

**Progress:** See the [M1 evidence inventory](M1-EVIDENCE.md). The remaining
unchecked work and scope decisions are open.

**Exit:** All increments have linked evidence or an explicitly approved
variance; the milestone status and remaining work are recorded.

### M2: Reference and conformance

- [ ] **M2.1** Probe control defaults, properties, errors and event order
  against Microsoft controls. The [hosted ListView fixture][list-reference]
  records five layout defaults and their ranges in 6.00.8177.
- [ ] **M2.2** Add rendering probes for ProgressBar orientation and fill,
  including REQ-0026. The [hosted layout fixture][progress-reference]
  records native styles for all four settings. The
  [scaling fixture][scaling-reference] records proportional fill on the
  original and painted extent in WFC before and after fullscreen scaling.
  Exact pixel comparison across Windows configurations remains open.
- [ ] **M2.3** Record differences and implement regression tests for each
  confirmed mismatch.

**Exit:** All increments have linked evidence or an explicitly approved
variance; the milestone status and remaining work are recorded.

### M3: Control behavior

- [ ] **M3.1** Close prioritized evaluator and native control gaps with one
  requirement and test per increment.
- [ ] **M3.2** Complete image-list drawing and overlays, ListView hover and
  input event paths.
- [ ] **M3.3** Validate persistence and representative WFC forms against
  reference fixtures.

**Exit:** All increments have linked evidence or an explicitly approved
variance; the milestone status and remaining work are recorded.

### M4: COM interoperability

- [ ] **M4.1** Verify Microsoft and WFC class identifiers, activation and
  registry restoration.
- [ ] **M4.2** Test a Microsoft-typelib client and event delivery through
  supported hosts.
- [ ] **M4.3** Keep foreign-container hosting deferred for WFC 1.0 unless
  separately approved.

**Exit:** All increments have linked evidence or an explicitly approved
variance; the milestone status and remaining work are recorded.

### M5: Release readiness

- [ ] **M5.1** Disposition all in-scope matrix rows and update compatibility
  records.
- [ ] **M5.2** Run x64 locally and collect x86 and ARM64 CI results.
- [ ] **M5.3** Complete traceability, packaging and release records for the
  approved claim.

**Exit:** All increments have linked evidence or an explicitly approved
variance; the milestone status and remaining work are recorded.

## Verification and completion gate

- Every in-scope requirement has a status and linked test or reference
  evidence; unknowns and unsupported behavior are not counted as passing.
- Record reference component, environment, expected and actual behavior,
  and a disposition for each difference. Update compatibility documentation
  in the same increment as behavior or evidence changes.
- Run the library commit gate and x64 verification locally; use CI for x86
  and ARM64. Validate standalone and WFC integration when each is claimed.
- Record approved exclusions, platform results, package verification and
  release readiness before declaring the agreed scope complete.

[progress-reference]: evidence/reference/6.00.8177-progressbar-layout.txt
[list-reference]: evidence/reference/listview-layout.txt
[scaling-reference]: evidence/reference/6.00.8177-progressbar-scaling.txt

## Dependencies and decisions

Reference systems, test fixtures, provider availability and any foreign
client or host support must be identified before their corresponding
increments can close. Existing approved WFC deferrals remain in force.
Library changes that require WFC integration are coordinated separately;
this plan does not authorize changes to the parent WFC repository.
