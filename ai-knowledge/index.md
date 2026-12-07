# ai-knowledge — index

Routing only. This folder holds the facts that **no upstream doc owns**: how the Flatpak is built,
installed and verified on this machine, what my fork's branch changes, and measurements from my own
footage. Read this file, open exactly one row. Loading a second knowledge file "to be safe" means
the row is wrong — fix the row ([meta/kontextsteuerung.md](./meta/kontextsteuerung.md)).

## Always

| When                                        | Load                                                            |
| ------------------------------------------- | --------------------------------------------------------------- |
| Before any code or doc work in this repo    | `docs/agent-guide.md` (hard rules: clean room, no pushing, worktree, both looks) |
| Adding, splitting or moving anything here   | [meta/kontextsteuerung.md](./meta/kontextsteuerung.md)          |

## Who owns which fact

One fact, one home. Check this **before writing a new fact**.

| Fact | Owner |
| --- | --- |
| Flatpak manifest: modules, pinned versions, permissions, cleanup, the in-sandbox smoke test | `packaging/flatpak/org.kinoklip.Kinoklip.yml` |
| The GitHub Flatpak pipeline as upstream runs it: build container, arch matrix, signing, OSTree publish to `SeniorMatt/kinoklip-flatpak`, install commands for users, release automation | `packaging/linux/readme.md` section _Flatpak_ + `.github/workflows/flatpak.yml` comments |
| Arch container build, ctest groups, AppImage dev builds, Nix, host fallback toolchain, the headless command layer | `docs/building.md` |
| Intended behaviour and what is still missing (project colour management, per-clip Input Color Space, camera gamuts) | `docs/behavior-spec.md` rows 205.8 and 206.6, `docs/color-page.md` |
| Available colour-space / transfer-function names in the Color Space Transform effect | `kGamutEntries` and `kTransferEntries` in `src/core/ColorSpaces.cpp`, enums in `src/core/ColorSpaces.h` |
| Hard rules, worktree workflow, review and test policy | `docs/agent-guide.md` |
| **Local Flatpak build recipe on this machine** (commands, cache, building another branch, timings) | [flatpak/local-build.md](./flatpak/local-build.md) |
| **Installing a local Flatpak over my app and verifying it** (branches, remotes, LUT check, GPU check) | [flatpak/install-and-verify.md](./flatpak/install-and-verify.md) |
| **Building a Flatpak of my branch on GitHub from my fork** | [flatpak/github-build.md](./flatpak/github-build.md) |
| **Host build here without the Arch container** (cmake flags, fixtures, clang-format trap) | [host/build-without-container.md](./host/build-without-container.md) |
| **Test baseline and machine safety on this host** (known host failures, load limits) | [host/test-baseline.md](./host/test-baseline.md) |
| **Which commits and diffs are mine on `luttabfix`, and the upstream PR state** | [branch/luttabfix.md](./branch/luttabfix.md) |
| **State and measurements of my `proxy-display-geometry` branch** | [branch/proxy-display-geometry.md](./branch/proxy-display-geometry.md) |
| **The fork's `main` as integration branch: what it contains, what may be pushed to which remote, how to update it** | [branch/fork-main.md](./branch/fork-main.md) |
| **Measured D-Log M grading behaviour on my own footage** | [color/dlog-m-grading.md](./color/dlog-m-grading.md) |

## By task / question

| Task or question | Load first | Only if that leads there |
| --- | --- | --- |
| "Build the Flatpak here", "rebuild after my change", "build this branch as a Flatpak" | [flatpak/local-build.md](./flatpak/local-build.md) | [branch/proxy-display-geometry.md](./branch/proxy-display-geometry.md) for which commit to build |
| "Install it over my app", "did my fix survive this build?", "which Kinoklip am I running?" | [flatpak/install-and-verify.md](./flatpak/install-and-verify.md) | — |
| "Build the Flatpak on GitHub", "get the ARM64 bundle", "artifact of my branch" | [flatpak/github-build.md](./flatpak/github-build.md) | `packaging/linux/readme.md` _Flatpak_ for the upstream pipeline |
| "Build / configure Kinoklip here without the container", "no space left", "clang-format makes a mess" | [host/build-without-container.md](./host/build-without-container.md) | — |
| "Is this test failure mine?", "run the quick group here", "the box crashes / the GPU resets" | [host/test-baseline.md](./host/test-baseline.md) | — |
| "What did I change in this repo?", "is the tab fix upstream yet?", "prepare / update the pull request" | [branch/luttabfix.md](./branch/luttabfix.md) | — |
| "Test the proxy / rotated-media fix in the app", "what still needs verifying on that branch?" | [branch/proxy-display-geometry.md](./branch/proxy-display-geometry.md) | [flatpak/install-and-verify.md](./flatpak/install-and-verify.md) if it must go into the installed app |
| "Put my branches into main", "is the installed app the same as main?", "may I push this?" | [branch/fork-main.md](./branch/fork-main.md) | — |
| Grading DJI D-Log M clips, oversaturated skin, where to put a 3D LUT in the chain, which Color tools exist here | [color/dlog-m-grading.md](./color/dlog-m-grading.md) | `docs/behavior-spec.md` 205.8 / 206.6 for the missing upstream features |
| Any other build question (AppImage, Nix, container, tests) | `docs/building.md` | `packaging/linux/readme.md` |

## What belongs here (and what does not)

- **Here:** this machine's paths and state, fork-only branches, recipes that upstream docs
  explicitly do not cover ("Nothing is built locally"), measurements of my own media and LUTs.
- **Not here:** upstream build-system reference, behaviour specs, code style, component design —
  those live in `docs/` and `packaging/`; link to them, do not copy them.
- **Folder names must not collide with the repo `.gitignore`.** Its line 1 (`build/`) silently matched
  `ai-knowledge/build/`, so the Flatpak recipes sitting there were never tracked by git. They are now
  under `flatpak/` and `host/`; never recreate `ai-knowledge/build/`. Check any new folder with
  `git check-ignore -v <file>` before assuming it is tracked.
