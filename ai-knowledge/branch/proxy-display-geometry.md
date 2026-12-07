# Branch `proxy-display-geometry` — proxy geometry of rotated media

Fork-local note about a branch that is meant **for upstream**: it contains no `AGENTS.md` and no
`ai-knowledge/` (those live only in the main checkout on `luttabfix`), so it can be PR'd as it is.
Nothing here was pushed or merged. Re-verify the state with the commands at the bottom.

## State (checked 2026-12-07)

| Item | Value |
| --- | --- |
| Worktree | `/mnt/ssd3/Development/Git/cutwise-wt/proxy-display-geometry` |
| Branch / commit | `proxy-display-geometry`; the fix itself is `67343545` "Project files keep the display size; proxies of rotated media stay portrait" (17 files, +366 −38). Since 2026-12-07 the branch tip is the merge `c034e73f`, which brings current `upstream/main` (`5f4205b7`) into it |
| Base | originally `f5eb82ca` = `upstream/main` at the time; after `git merge main` on 2026-12-07 it sits on current upstream |
| Pushed / merged | merged into the fork's `main` (`36423748`) on the owner's instruction on 2026-12-07 and `main` pushed to `origin`; nothing was ever pushed to `upstream`. Upstream itself still has no pull request for it |
| Flatpak source | detached `56517cb2` = `67343545` + cherry-picked fork-only LUT fix `440ea748`, worktree `/mnt/ssd3/Development/Git/cutwise-wt/proxy-flatpak-src`. That cherry-pick is **only** there, not on this branch |

## What the change does (one paragraph, code owns the detail)

`media::MediaInfo::displayWidth/displayHeight/sampleAspectRatio` were computed by `probe()` at import
only; project files never wrote them, so every reloaded pool item had display size 0 and both proxy
paths (`ProxyRef::displaySize` in `src/render/ProxySelection.cpp`, `proxySize()` in
`src/export/ProxyMedia.cpp`) fell back to the coded size — rotated phone / DJI clips got
landscape-with-bars proxies and proxied frames were drawn into a landscape quad. Now
`media::applyDisplaySize()` (`src/media/MediaProbe.cpp`, declared in `MediaInfo.h`) is the single
source of truth for probe, decoder and loader; project files store an optional `"sar"` and the loader
recomputes the display size without re-probing. A linked file whose aspect differs from the clip's
display aspect returns the new `LinkState::Mismatch` (`linkAspectMismatch()`, 5 % per-axis tolerance
in `src/core/MediaLinks.cpp`), so it is never played and shows as "Wrong aspect ratio" /
"Wrong aspect ratio (regenerate)" with an amber `P!` in the media pool. Behaviour spec: new rows
229.1 and 229.2. No `formatVersion` bump: `"sar"` is optional and files without it load as square
pixels (a test deletes the key to prove it).

## Measured on the host toolchain 2026-12-07 (see [../host/test-baseline.md](../host/test-baseline.md))

```
ctest -R 'proxies|medialinks|serialization|probe|^test_mediamanagement$'  -> 7/7 pass
test_proxies 7 passed · test_medialinks 11 · test_serialization 12 · test_mediamanagement 3
quick group (293 tests) fully covered: only the 6 known host failures
```

After merging current upstream into the branch (`c034e73f`, one conflict only, in
`docs/behavior-spec.md`: upstream's 228.7 / 228.8 rows stay in section 228 and my section 229
follows), the same set plus upstream's own new tests passed: 8/8 including `test_export` (7.75 s)
and `test_probe`. See [fork-main.md](./fork-main.md) for how the merge was done.

Fails-without-the-fix proof (only `src/core/Serialization.cpp` reverted, rest of the fix kept):
`test_serialization projectSaveLoad` `Actual (reloaded->info.displayWidth): 0, Expected (1080)`,
`mediaInfoDisplayGeometrySurvivesSaveLoad` `Actual (back.displayWidth): 0, Expected 2160`,
`test_proxies rotatedSourceKeepsGeometry` `Actual 0, Expected (item.info.displayWidth) 360`.

Formatting: `git diff -U0 | clang-format-diff -p1 -style=file` is empty; `scripts/format.sh` was not
run tree-wide (host clang-format disagrees with the version the tree was formatted with, see
[../host/build-without-container.md](../host/build-without-container.md)).

## Checked by hand, and what is still open

- "Both looks" check (Kinoklip look, Breeze Dark, Breeze Light): done 2026-12-06 with the real Breeze
  style and Breeze icon themes installed here — list view shows "Wrong aspect …" in the Proxy column,
  icon view shows the amber `P!`. Not repeated on 2026-12-07 (that run only added a comment).
- Cosmetic follow-up nobody has done: the Proxy column is narrow, so the text elides, and the row
  ToolTipRole does not include link text. A tooltip needs new `tr()` strings;
  `scripts/translation_sources.py --check` does not require `.ts` entries for plain `tr()` in widgets.
- Not tested: ASan / `scripts/check_leaks.sh` / `ctest -L soak` (no container here), real sound card,
  real desktop session behaviour. The GUI proxy generation itself has only been exercised by hand on
  `/mnt/ssd3/Development/kkproxy-check/` (`rotated_portrait.mp4` portrait clip,
  `wrong_aspect_landscape.mov` as a bad hand-linked proxy, `readme.md` with the steps).

```sh
cd /mnt/ssd3/Development/Git/cutwise-wt/proxy-display-geometry && git log --oneline -2 && git status --short
```
