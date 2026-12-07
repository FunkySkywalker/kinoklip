# Branch `luttabfix` — what is mine here

Facts about this checkout's git state and the one change I carry. Re-verify with the commands given
before acting on any "upstream does not have it" claim below.

## Remotes and branch state

| Name | URL | Note |
| --- | --- | --- |
| `origin` | `git@github.com:FunkySkywalker/kinoklip.git` | my fork; push target |
| `upstream` | `https://github.com/SeniorMatt/kinoklip.git` | fetch only; its **push URL is `https://invalid.invalid/no-push-to-upstream.git`** on purpose, so an accidental `git push upstream` cannot happen |

- `luttabfix` = `upstream/main` merged in as `b2cf57a1` (Kinoklip 1.15.0 with colour management,
  DCTL, Magic Mask, as of 2026-12-06) plus my own commit `440ea748`.
- As of 2026-12-07 this branch is **merged into the fork's `main`** (see
  [fork-main.md](./fork-main.md)); the branch itself is kept as the history of the tab fix.
- The merge and my commit are **not pushed to `origin` yet** as of writing.
- Diff against upstream: `git diff --stat upstream/main...HEAD` →
  `src/render/CubeLut.cpp` and `tests/render/test_videoeffects2.cpp` only.

## The change: a `.cube` keyword may end at a tab

`CubeLut::parse` ended a keyword line at the first **space** only. DJI's own LUT downloads write
`LUT_3D_SIZE<TAB>33` (with CRLF), so the whole line became the keyword, the size was never read,
`loadCubeLut()` returned null and the LUT silently did nothing — one line in the session log,
nothing in the UI. The fix treats the earlier of space or tab as the keyword terminator
(`src/render/CubeLut.cpp`, around lines 86-89).

Test: `tests/render/test_videoeffects2.cpp`, the `tabbed` and `tabbedDomain` cases (tab-separated
`LUT_3D_SIZE`, `DOMAIN_MIN`, `DOMAIN_MAX`, `LUT_1D_SIZE`).

Upstream status — re-check before writing anything to upstream:

```sh
git fetch upstream
git grep -n "indexOf('\\\\t')" upstream/main -- src/render/CubeLut.cpp || echo "NOT FIXED upstream"
```

Last checked: upstream/main `f5eb82ca`, not fixed.

## Pull request hygiene

This folder (`ai-knowledge/`) and the root `AGENTS.md` are **fork-local** — personal paths, machine
state and measurements. They must not appear in an upstream pull request. Therefore:

- Do not open the CubeLut pull request from `luttabfix` once these docs are committed here.
- Cut a clean branch off upstream and cherry-pick only the code commit:
  ```sh
  git fetch upstream
  git checkout -b cubelut-tab-keyword upstream/main
  git cherry-pick 440ea748
  git diff upstream/main...HEAD --stat        # must show only CubeLut.cpp + test_videoeffects2.cpp
  ```
- Per `docs/agent-guide.md` an agent never pushes, tags or opens anything on GitHub; prepare the
  branch and report, and let the owner push.

## What the branch gives me in the app

Flatpak `org.kinoklip.Kinoklip//master` = 1.15.0 plus the tab fix, re-verified 2026-12-07
(pixel-identical to the reference frame). The build installed now also carries the proxy geometry
fix of [proxy-display-geometry.md](./proxy-display-geometry.md); commands and the measured numbers
are in [../flatpak/install-and-verify.md](../flatpak/install-and-verify.md).

New colour tools from the 1.15.0 merge, in Edit page > Effects library > Video Effects > Color
(German: Videoeffekte > Farbe): Color Space Transform, ACES Transform, Gamut Mapping, Chromatic
Adaptation, Color Compressor, DCTL.

Still missing upstream (open rows in `docs/behavior-spec.md`): project-level colour management and a
per-clip Input Color Space (row 206.6), D-Log / D-Log M in the Color Space Transform gamma list
(row 205.8), effects on Color page nodes. Practical consequences for my DJI footage:
[../color/dlog-m-grading.md](../color/dlog-m-grading.md).
