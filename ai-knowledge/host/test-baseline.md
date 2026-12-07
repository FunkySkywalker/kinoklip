# Test baseline on this host (and how not to crash the box)

Rules for running tests with the host toolchain ([build-without-container.md](build-without-container.md)).
All of this is about **this** machine: the owner's live GNOME session, one AMD Radeon RX 9070 XT and
Mesa 26.3.1 are shared with the tests.

## Machine safety (the owner's box crashed twice)

- Build and test with `-j1` / `-j2`. Never `-j4`+ full-tree rebuilds, never `-j6`.
- Never run several Qt/OpenGL tests, compositor tests or `kinoklip --screenshot` runs at the same time.
- Expect GPU resets from the tests themselves. Observed while running `test_videoeffects` and
  `test_compositor`:
  `radv/amdgpu: The CS has been cancelled because the context is lost. This context is guilty of a hard recovery.`
  `radv: GPUVM fault detected at address 0x8000003ff000.`
  A GPUVM fault is a hard recovery of the card the desktop is drawing on — treat it as a warning sign,
  not as a test result.
- Keep shell timeouts at or below 110 s and poll; the owner objected to 1200/1800 s waits.
- `/tmp` is gone after every reboot, so save anything you may need (see the stash trick below).

## Known failing tests on this host (2026-12-07, quick group = 293 tests)

| Test | Failure text | Cause |
| --- | --- | --- |
| `test_videoeffects` | 4 of 33 functions fail: `chromaKeyGreenScreen`, `chromaKeyStableAcrossBitDepth`, `chromaKeyMatteProcessing`, `garbageMatteRestrictsTheKey` | GPU / Mesa: the failing pixel assertion even moves between runs; **proven** pre-existing (everything stashed, target rebuilt from clean `upstream/main`, same 4 functions fail) |
| `test_compositor` | `yuvToRgb(709 limited 420p)` `rgba(0,77,0,255)` out of tolerance (once `0,72`) | host Mesa colour path |
| `test_titlelayers` | `goldenSingleText()` pixel comparison | host fonts |
| `test_fontreload` | `QFontDatabase::families().contains(family)` false | host fonts |
| `test_gallery` | `exportStill` → "tifUnsupported image format" | host Qt has no TIFF image plugin |
| `test_translations` | "87 texts are translated at run time but lupdate did not find them" | host lupdate/Qt linguist version |

All six reproduce on clean `upstream/main`, so they are host toolchain, not a change of mine. Do not
weaken or skip them (`docs/agent-guide.md`, "Tests: stricter than usual") — report them as host
failures and quote the exact text.

## Run the quick group without blowing up

```sh
KK_NO_AUDIO=1 QT_QPA_PLATFORM=offscreen ctest --test-dir build-quick -L quick -j1 -I 250,260 --output-on-failure
```

- `-I a,b` indexes into the filtered list, same order as `-L quick -N` (that listing pads the number:
  `Test  #12`), so get the names with `-L quick -N | grep -E '^\s+Test'`.
- Do it in batches of ~10 with `-j1`; a whole group in one call does not fit the 110 s rule.
- Targeted runs use `-R '<pattern>'`; `check_translations`, `check_status`, `check_test_groups`,
  `check_issue_forms`, `check_vim_docs` are part of the quick group and pass here.

## Proving a failure is pre-existing (without losing my work)

```sh
git diff > /tmp/fix-backup.patch          # always first
git stash push -m "temp pre-existence check"
cmake --build build-quick -j2 --target <the one test>   # ~250 targets, about 6 min
<run the test>; git stash pop
diff /tmp/fix-backup.patch <(git diff) && echo IDENTICAL  # proof the worktree is back intact
```

For a one-file revert a path-limited stash is cheaper: `git stash push -- src/core/Serialization.cpp`.

## Not testable on this machine

ASan and `scripts/check_leaks.sh`, `ctest -L soak`, the container builds (no podman), a real sound
card (`KK_NO_AUDIO=1` everywhere), and GUI looks in a real session — those are either impossible
here or only covered by hand, and reports must say which.
