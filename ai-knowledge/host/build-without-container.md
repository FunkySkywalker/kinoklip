# Host build without the container (this machine, no podman)

`docs/building.md` names the Arch container (`kk-arch`, via podman) as the primary build. There is
**no podman and no `kk-arch` on this machine**, so `scripts/test.sh` cannot run and the container
builds (AppImage in Arch, ASan, leak checks) are impossible here. Everything below is the host
fallback that does work, measured 2026-12-06/07. Host: 24 cores, 30 GB RAM, Ubuntu with Qt 6,
Mesa 26.3.1, AMD Radeon RX 9070 XT, on the owner's live GNOME session.

## Configure

```sh
QT6MM=/mnt/ssd3/Development/.kk-hostdeps/prefix/usr/lib/x86_64-linux-gnu/cmake/Qt6Multimedia
cmake -S . -B build-quick -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS=-g0 -DCMAKE_C_FLAGS=-g0 \
  -DQt6Multimedia_DIR=$QT6MM \
  -DCMAKE_DISABLE_FIND_PACKAGE_Qt6GuiPrivate=ON
cmake --build build-quick -j2
```

| Flag | Why it is needed here |
| --- | --- |
| `-DQt6Multimedia_DIR=…` | Qt6 Multimedia **runtime** libs are installed, the CMake dev files are not; they were unpacked from the .deb into `/mnt/ssd3/Development/.kk-hostdeps/` (no root, no sudo password on this box) |
| `-DCMAKE_DISABLE_FIND_PACKAGE_Qt6GuiPrivate=ON` | `qt6-base-private-dev` is only in Ubuntu Pro/ESM here. The XDG-portal parent-window feature is then off, which the app treats as optional |
| `-DCMAKE_CXX_FLAGS=-g0` | a test executable is ~42 MB instead of ~776 MB. A RelWithDebInfo build of all 646 test executables once filled `/mnt/ssd3` ("No space left on device") |

Build **only the targets you need** (`cmake --build build-quick -j2 --target test_proxies
test_serialization …`): a header touch rebuilds ~1476 targets otherwise. Test binaries land in
`build-quick/` (flat), not in `build-quick/tests/…`. `build-quick/` reached 15 GB with the subset
built so far; `/mnt/ssd3` is 458 GB and stayed around 25 % used.

## Test fixtures

The `ln -s ~/cutwise/tests/data/generated …` step in `docs/agent-guide.md` points at a folder that
does not exist on this machine. Instead run `scripts/make_test_media.sh`, which generates
`tests/data/generated/` inside the checkout (gitignored, 22 fixtures). The rotated fixture used for
geometry work is `rotated_portrait.mp4`: coded 640x360 with a 90 degrees matrix (displays 360x640),
25 fps, 2 s, red marker in the coded top-left corner, which is displayed top right.

## clang-format: never run scripts/format.sh tree-wide here

Host `clang-format-20` and `clang-format-21` both reformat untouched repo files (measured: 15 spots
in `src/core/Project.cpp`, 36 in `src/render/Compositor.cpp`) — the tree was formatted with another
version. Check only your own hunk instead; empty output means it is clean:

```sh
git diff -U0 | clang-format-diff -p1 -style=file
```

## What the host build cannot replace

ASan, `scripts/check_leaks.sh`, `ctest -L soak`, the AppImage-in-Arch release build and the
Flatpak's own container build all need the container — see
[../flatpak/local-build.md](../flatpak/local-build.md) for the Flatpak here, and
[test-baseline.md](test-baseline.md) for what fails on this host and why.
