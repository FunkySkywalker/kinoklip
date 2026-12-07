# Fork `main` — the integration branch on this machine

My fork's `main` is where everything local is combined. Re-verify before acting:
`git -C /mnt/ssd3/Development/Git/kinoklip log --oneline -6 main`.

## What it contains (checked 2026-12-07, head `36423748`)

The owner pulled upstream while this was being done, so `main` had already moved from `f5eb82ca` to
`5f4205b7` before the merges; always re-read the tips with the command above instead of trusting a
captured hash.

| Layer | Commits |
| --- | --- |
| upstream Kinoklip | `5f4205b7` = `upstream/main` at that moment (1.15.0 era, ProRes fixed-quantiser export, export speed, true 24/30/60 fps frame rates) |
| my LUT fix | `440ea748` — `.cube` keyword may end at a tab (DJI's own files); see [luttabfix.md](./luttabfix.md) |
| my proxy geometry fix | `67343545`; see [proxy-display-geometry.md](./proxy-display-geometry.md) |
| fork-local only | `AGENTS.md`, `ai-knowledge/`, `.gitignore` with `.idea/` |

Never open an upstream pull request from this branch: it carries `AGENTS.md` and `ai-knowledge/`.
Cut a clean branch off `upstream/main` and cherry-pick the one code commit instead
(`docs/agent-guide.md`, and the PR-hygiene note in [luttabfix.md](./luttabfix.md)).

## Remotes and what may be pushed

| Remote | Push URL | Rule |
| --- | --- | --- |
| `origin` = `FunkySkywalker/kinoklip` | SSH, works | push here **only when the owner says so** |
| `upstream` = `SeniorMatt/kinoklip` | `https://invalid.invalid/no-push-to-upstream.git` on purpose | never pushable, never PR from here |

`docs/agent-guide.md` says an agent does not push; a push happens only on the owner's explicit
instruction, and never with `--force`.

## Updating main again (the sequence that worked on 2026-12-07)

```sh
git fetch upstream
git -C /mnt/ssd3/Development/Git/cutwise-wt/proxy-display-geometry merge --no-edit <upstream-tip>
#   conflict here was only docs/behavior-spec.md: upstream's new 228.x rows keep their place in
#   section 228, my "## 229." section follows them; rows are never renumbered
cmake --build build-quick -j2 --target test_proxies test_medialinks test_serialization \
  test_mediamanagement test_probe test_export            # then: same ctest -R pattern, -j1
cd /mnt/ssd3/Development/Git/kinoklip && git checkout main
git merge --no-edit luttabfix && git merge --no-edit proxy-display-geometry
git diff --stat proxy-display-geometry main -- src tests docs packaging   # only expected extras
git push origin main
```

Merge a feature branch onto current main **first** (that is where the warm `build-quick` lives), so
the merged tree is the one that gets tested — merging main into a feature branch is fine, the other
way around is what the owner does.

## Flatpak note

The installed `org.kinoklip.Kinoklip//master` was built from the older combined commit `56517cb2`
(base `f5eb82ca`), so it does **not** contain the upstream work merged into `main` afterwards
(ProRes quantiser, export speed, exact 24/30/60 frame rates, CLI GPU probe). Rebuild from `main`
when those matter — [../flatpak/local-build.md](../flatpak/local-build.md).
