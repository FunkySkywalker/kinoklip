# Flatpak of my branch on GitHub (my fork)

The pipeline itself is upstream's: `.github/workflows/flatpak.yml`, described in
`packaging/linux/readme.md` section _Flatpak_. Only the fork-specific decisions are here.

## Fork state

- Actions are **active** on `FunkySkywalker/kinoklip` (checked with
  `gh workflow list --repo FunkySkywalker/kinoklip`: ARM64 release, Dev build, Flatpak, Nix, Website).
- The fork has **no** `FLATPAK_DEPLOY_KEY` / `FLATPAK_GPG_PRIVATE_KEY`, and must never gain them:
  the `publish` job signs and force-pushes to `SeniorMatt/kinoklip-flatpak`. Always run with
  `publish=false`, which skips that job entirely and leaves the bundle as a workflow artifact.
- The workflow checks out a ref **of the repository it runs in**, so a branch that only exists
  locally cannot be built: push it to `origin` first
  (`git push -u origin <branch>`, and only when the owner said so).

## Run it

```sh
gh workflow run flatpak.yml --repo FunkySkywalker/kinoklip \
  -f ref=<branch-or-tag> -f branch=nightly -f publish=false
gh run list --repo FunkySkywalker/kinoklip --workflow=flatpak.yml --limit 3
gh run watch <run-id> --repo FunkySkywalker/kinoklip
gh run download <run-id> --repo FunkySkywalker/kinoklip -n Kinoklip-flatpak-nightly-x86_64
```

- Inputs: `ref` (branch/tag/commit), `manifest_ref` (take `packaging/flatpak` from another ref, for
  a tag older than the manifest), `branch` (`nightly` or `stable`), `publish` (boolean, **default
  true** — the one that must be turned off on the fork).
- Matrix: `x86_64` on `ubuntu-24.04` and `aarch64` on `ubuntu-24.04-arm`, both in
  `ghcr.io/flathub-infra/flatpak-github-actions:kde-6.11`, `timeout-minutes: 180`. Artifact per
  arch: `Kinoklip-flatpak-<branch>-<arch>` containing `Kinoklip-<branch>-<arch>.flatpak`, kept 14 days.
- The `cache-key` contains `github.sha`, so each run restores nothing from an earlier commit: a
  GitHub run rebuilds FFmpeg, x264/x265, libheif, LibRaw and ONNX Runtime. For an x86_64 iteration
  loop use the local build ([local-build.md](./local-build.md), about 4 minutes for an app-only
  rebuild and about 15 minutes when the dependency cache was invalidated); use
  GitHub only when the point is the CI environment or ARM64.

## Install the artifact

```sh
flatpak install --user --bundle Kinoklip-nightly-x86_64.flatpak
flatpak run org.kinoklip.Kinoklip//nightly --version
```

The workflow's own smoke test (`flatpak install --bundle`, then
`flatpak run --env=QT_QPA_PLATFORM=offscreen --command=kinoklip org.kinoklip.Kinoklip --version`)
already ran in CI, so an artifact that exists has started once offscreen.

Branch naming on this machine afterwards: `//nightly` (this artifact), `//master` (local build),
`//stable` (official release). See [install-and-verify.md](./install-and-verify.md).

## Never do from here

Nothing is ever published, tagged or pushed to `SeniorMatt/*` — the release and Flatpak repository
belong to the owner (hard rule in `docs/agent-guide.md`).
