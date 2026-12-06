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
| **Local Flatpak recipe on this machine** (commands, cache dirs, install remote, LUT verification) | [build/flatpak-local.md](./build/flatpak-local.md) |
| **Building a Flatpak of my branch on GitHub from my fork** | [build/flatpak-github.md](./build/flatpak-github.md) |
| **Which commits and diffs are mine on this branch, and the upstream PR state** | [branch/luttabfix.md](./branch/luttabfix.md) |
| **Measured D-Log M grading behaviour on my own footage** | [color/dlog-m-grading.md](./color/dlog-m-grading.md) |

## By task / question

| Task or question | Load first | Only if that leads there |
| --- | --- | --- |
| "Build the Flatpak here", "rebuild after my change", "install it over my app", "did the LUT fix survive this build?" | [build/flatpak-local.md](./build/flatpak-local.md) | [branch/luttabfix.md](./branch/luttabfix.md) for what is in the build |
| "Build the Flatpak on GitHub", "get the ARM64 bundle", "artifact of my branch" | [build/flatpak-github.md](./build/flatpak-github.md) | `packaging/linux/readme.md` _Flatpak_ for the upstream pipeline |
| "What did I change in this repo?", "is the tab fix upstream yet?", "prepare / update the pull request" | [branch/luttabfix.md](./branch/luttabfix.md) | — |
| Grading DJI D-Log M clips, oversaturated skin, where to put a 3D LUT in the chain, which Color tools exist here | [color/dlog-m-grading.md](./color/dlog-m-grading.md) | `docs/behavior-spec.md` 205.8 / 206.6 for the missing upstream features |
| Any other build question (AppImage, Nix, container, tests) | `docs/building.md` | `packaging/linux/readme.md` |

## What belongs here (and what does not)

- **Here:** this machine's paths and state, fork-only branches, recipes that upstream docs
  explicitly do not cover ("Nothing is built locally"), measurements of my own media and LUTs.
- **Not here:** upstream build-system reference, behaviour specs, code style, component design —
  those live in `docs/` and `packaging/`; link to them, do not copy them.
