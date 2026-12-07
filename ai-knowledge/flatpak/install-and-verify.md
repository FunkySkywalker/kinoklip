# Flatpak install and verification on this machine

## What is installed (checked 2026-12-07)

| Ref | Origin | Contains |
| --- | --- | --- |
| `org.kinoklip.Kinoklip//master` | `kinoklip-local` = `file:///mnt/ssd3/Development/Git/kinoklip/build-flatpak-repo`, `no-gpg-verify` (local builds are unsigned) | `upstream/main` `f5eb82ca` + the proxy display-geometry fix `67343545` + the fork-only LUT fix `440ea748`. Built from detached commit `56517cb2` in `/mnt/ssd3/Development/Git/cutwise-wt/proxy-flatpak-src` |
| `org.kinoklip.Kinoklip//stable` | `kinoklip` = `https://seniormatt.github.io/kinoklip-flatpak/repo/` | official signed 1.15.0, untouched |

This machine has two branches of one app id, so **name the branch**: `flatpak run
org.kinoklip.Kinoklip//master`. The icon is safe: flatpak's exported desktop entry says
`Exec=/usr/bin/flatpak run --branch=master …`, which is why local builds go to `master`. A one-off
test branch (`//proxyfix` plus remote `kinoklip-proxy`) was created on 2026-12-07 and removed again:
`flatpak uninstall --user org.kinoklip.Kinoklip//<branch>` then
`flatpak remote-delete --user <remote>`.

## Install a new local build over the normal app

```sh
flatpak remote-add --user --if-not-exists --no-gpg-verify kinoklip-local \
  file:///mnt/ssd3/Development/Git/kinoklip/build-flatpak-repo
flatpak install --user --reinstall kinoklip-local org.kinoklip.Kinoklip//master -y
```

flatpak-builder appends to that repo, so the previous export is still there as the parent commit
(`ostree --repo=build-flatpak-repo log app/org.kinoklip.Kinoklip/x86_64/master`): the LUT-only build
is `89686de3…`, its successor (the one now installed) `9048f746…`. There is no documented flatpak
flow to reinstall an older commit from that repo here — to get an old build back, rebuild that
branch ([local-build.md](local-build.md)).

## Verify the installed app (in this order)

```sh
flatpak run org.kinoklip.Kinoklip//master --version
flatpak run --command=sh org.kinoklip.Kinoklip//master -c "grep -c '<string only the new code has>' /app/bin/kinoklip"
flatpak run org.kinoklip.Kinoklip//master --graphics-check <clip>   # card, driver, decode path, then exit
```

Grep the binary for a user-visible string that only the new code contains (for the proxy fix:
`Wrong aspect ratio`, count 2). Do not grep for C++ identifiers — a Release build has none.
`--graphics-check` on this box (2026-12-07): OpenGL 4.6 Core, Mesa 26.2.7 inside the runtime
(host builds use host Mesa 26.3.1), AMD Radeon RX 9070 XT, VAAPI and Vulkan both open, test picture
read back correct.

## Does the fork-only LUT fix survive this build?

```sh
cd /mnt/ssd3/Development/Git/kinoklip/logs/lutab
flatpak run org.kinoklip.Kinoklip//master --render-frame petz_dji_original_tab.kkproj 30 chk_tab.png
flatpak run org.kinoklip.Kinoklip//master --render-frame petz_off.kkproj 30 chk_off.png
python3 - <<'PY'
import numpy as np; from PIL import Image
a=lambda p: np.asarray(Image.open(p).convert("RGB"),dtype=np.float64)
print("tab vs frame_patched_tab", np.abs(a("chk_tab.png")-a("frame_patched_tab.png")).mean())
print("tab vs no-LUT frame     ", np.abs(a("chk_tab.png")-a("chk_off.png")).mean())
PY
```

Measured 2026-12-07: **0.0** against the verified reference `frame_patched_tab.png`, and **12.27**
against the frame without a LUT (the official `//stable` build lands on the no-LUT side of that
gap). Frame size 2160x3840, rendered on the card. The fixtures in `logs/lutab/` reference clips and
LUTs under `/mnt/ssd4/VideoEdit/...` (this machine); `logs/` is gitignored, so if they are gone they
must be rebuilt from that media. Delete your own `chk_*.png` afterwards.

## Never

Nothing is published, tagged or pushed to `SeniorMatt/*` — the release and the Flatpak repository
belong to the owner (`docs/agent-guide.md`).
