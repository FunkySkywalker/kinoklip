# Flatpak build on this machine (local, from any branch)

Upstream documents no local build at all (`packaging/linux/readme.md` _Flatpak_: "Nothing is built
locally"). This recipe is for this machine only: no `podman` and no `kk-arch` container here, so
`flatpak-builder` runs directly on the host. Host tools: `flatpak-builder 1.4.8`; runtime
`org.kde.Platform` / SDK `org.kde.Sdk` 6.11 from flathub.

## Paths (this machine)

| Path | Size | Role |
| --- | --- | --- |
| `packaging/flatpak/org.kinoklip.Kinoklip.yml` | — | manifest; source is the checkout two levels up (`type: dir`, `path: ../..`) |
| `/mnt/ssd3/Development/Git/kinoklip/build-flatpak/` | ~0.85 GB | flatpak-builder app tree of the last main-checkout build |
| `/mnt/ssd3/Development/Git/kinoklip/build-flatpak-repo/` | ~1.6 GB | local OSTree repo; remote `kinoklip-local` points here (one commit per export, kept) |
| `/mnt/ssd3/Development/Git/kinoklip/.flatpak-builder/` | ~3.4 GB | shared state/cache: dependency sources, ccache, built modules |

## Build the checked-out branch of the main checkout

```sh
cd /mnt/ssd3/Development/Git/kinoklip && mkdir -p logs && \
systemd-run --user --scope -p CPUQuota=400% -p MemoryHigh=14G nice -n 10 \
  flatpak-builder --jobs=4 --ccache --force-clean --user --install-deps-from=flathub \
  --repo=build-flatpak-repo build-flatpak packaging/flatpak/org.kinoklip.Kinoklip.yml \
  > logs/flatpak-local-build.log 2>&1
```

`--force-clean` is required (`build-flatpak/` is never empty); it does not clear the cache.
Keep the `systemd-run` cap: the box has 24 cores and the owner's GNOME session plus its GPU are on
it — see [../host/test-baseline.md](../host/test-baseline.md) for why load has to stay low.

## Build a different branch or commit without touching the main checkout

The manifest imports **the whole tree two levels above the manifest**, and its `skip:` list only
covers `build`, `build-arch-release`, `build-asan`, `dist`, `logs`, `local`, `_site`, `.claude` —
not `build-quick`. So a worktree that holds a host build tree would drag ~15 GB into the sandbox.
Build from a clean detached checkout instead (`path: ../..` then resolves to that tree):

```sh
git worktree add --detach /mnt/ssd3/Development/Git/cutwise-wt/flatpak-src <commit>
cd /mnt/ssd3/Development/Git/cutwise-wt/flatpak-src   # 46 MB, no build dirs
# branch to export into: --default-branch=master   (default without it is also master)
systemd-run --user --scope -p CPUQuota=400% -p MemoryHigh=14G nice -n 10 \
  flatpak-builder --jobs=4 --ccache --force-clean --user --default-branch=master \
  --state-dir=/mnt/ssd3/Development/Git/kinoklip/.flatpak-builder \
  --repo=/mnt/ssd3/Development/Git/kinoklip/build-flatpak-repo \
  build-flatpak packaging/flatpak/org.kinoklip.Kinoklip.yml > logs/flatpak.log 2>&1
```

- `--state-dir` reuses the main checkout's cache, which is what makes a branch build cheap.
- One cherry-pick may be needed to keep both fixes in one app: the fork-only LUT fix
  (`440ea748`) is not in `upstream/main`, see
  [../branch/proxy-display-geometry.md](../branch/proxy-display-geometry.md).
- Remove the throwaway worktree afterwards: `git worktree remove --force <path>`.

## Timing (measured 2026-12-07, at the 4-core cap)

| Situation | Time |
| --- | --- |
| All dependency modules rebuilt (x264, x265, SVT-AV1, libass, FFmpeg, libde265, libheif, libraw, …) | about 15 min |
| Only the `kinoklip` module rebuilt, ccache warm (742 targets, mostly hits) | about 4 min |

The dependency cache is invalidated when flathub updates `org.kde.Platform` / `Sdk`, so a build that
was cheap last week can suddenly rebuild everything — that is not a manifest change.

## Before installing

```sh
flatpak build --socket=fallback-x11 --share=ipc --device=dri build-flatpak kinoklip --version
```

`flatpak build` has no Qt platform for GUI work; use `flatpak run` for anything that opens a window
(see [install-and-verify.md](install-and-verify.md)).
