# wfc-mscomctl Repository Instructions

This is the Windows Common Controls library (MSComctlLib) of WFC. It follows
the WSP baseline pinned in `wsp/`; the adoption record is
`docs/WSP-ADOPTION.md`. WFC (`Thewafflication/wfc`) carries this repository as
a submodule under `lib/`, runs the corpus programs in `tests/corpus`, and holds
the reference evidence the requirements cite.

## Owner Authorization

- Ordinary file edits within this repository and the current task scope do not
  require asking the owner for approval each time.
- Running the local build and test tooling is pre-authorized: `cmake`
  (configure and build), `ctest`, and `scripts/Invoke-Lint.ps1`.
- Run only the x64 configure, build and test locally
  (`pwsh -NoProfile -File scripts/Invoke-BuildTest.ps1`). Do not run local x86
  builds or ARM64 cross-builds; GitHub Actions validates those targets after a
  push.
- Commit and push only when the owner asks. Tags and releases are the owner's
  decision; a version tag runs the shared release workflow.
- Never modify the `wsp/` submodule from here; change WSP in its own
  repository and move the pin deliberately.
- Platform-enforced approval prompts must still be honored. Destructive actions
  and actions outside the repository or current task scope require their normal
  explicit authorization.

## Commit gate

`.pre-commit-config.yaml` is the gate (`pre-commit install` once):

0. `scripts/Start-CommitGate.ps1` (hook `wfc-gate-start`): takes the
   machine-wide lock `wfc-commit-gate.lock` in the temp folder, shared with
   WFC and every other WFC library, so only one gate runs at a time; a
   second commit while a gate runs is refused (wait for it). It then opens
   the always-on-top test progress window (`scripts/Show-TestProgress.ps1`),
   which follows `out/test-progress.log`: the lint and build stage lines and
   the `12/377 Test  #12: name ... Passed` lines that
   `scripts/Invoke-Tests.ps1` copies from ctest. Do not suppress or replace
   the window, and do not edit sources or start a second build or `ctest`
   in this checkout while a gate runs.
1. `scripts/Invoke-Lint.ps1`: WSP physical style
   (`wsp/tools/Test-SourceStyle.ps1`, 80 columns), clang-format 22.1.3,
   gersemi 0.29.2, PSScriptAnalyzer 1.25.0, YAML syntax, and pre-commit
   validation. Changes no files.
2. `scripts/Invoke-Build.ps1` (x64 debug configure and build), then
   `scripts/Invoke-Tests.ps1` (`ctest`, logged for the window).
   `scripts/Invoke-BuildTest.ps1` runs both for a manual check.

Install the pinned tools with
`python -m pip install --requirement requirements-dev.txt`. Never skip the
gate with `--no-verify`. To format, run `clang-format -i --style=file <file>`
and `python -m gersemi -i --definitions cmake wsp/tools/cmake -- <file>`.

## Style

- C and C++ follow `.clang-format` (WSP-LANG-0002): 4-space indent, 80
  columns, braces on every control body.
- CMake follows `.gersemirc` (WSP-LANG-0010); LF line endings everywhere
  (`.gitattributes`, `.editorconfig`).
- `tests/corpus` holds Visual Basic 6 programs and their expected output. They
  are fixtures, outside the source style, and must not be reformatted.
- `src/mscomctl_tables.cpp` is the generated member table from WFC's
  `scripts/New-UiControlTables.ps1`. Do not edit it by hand.
- `include/wfc/mscomctl/mscomctl.inc` contains the evaluator's control
  behavior and its host adapter.

## Requirements and test cases

Requirements are in `requirements/` (`REQ-NNNN`, one file each, named
`req-NNNN-<slug>.md`). Test cases are `TC-NNNN`, numbered from 0001 in this
library's own namespace: each has a specification `tests/tc-NNNN-<name>.tex`
(WSP test-case template, naming the requirements it verifies) and a runner
`tests/tc-NNNN-<name>.ps1`; the CTest names are `TC-NNNN-<name>` and the
corpus programs, the example and the table check (run by WFC) are the
implementations of the others (`tests/README.md`). Keep identifiers stable:
never renumber or reuse one. `docs/id-map.md` lists the numbers these
artifacts had in the WFC repository. Check traceability with
`pwsh -NoProfile -File scripts/Invoke-Traceability.ps1`.
