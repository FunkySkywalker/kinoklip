# Context control — how this folder is loaded and kept

## Loading (per task)

1. Read `ai-knowledge/index.md`, pick **one** row.
2. That row's target is the whole load. Follow a link out of it only when the target itself points
   there.
3. Never load a sibling knowledge file "to be safe". If a second file seems necessary, the index
   row is wrong — fix the row.

`AGENTS.md` at the repo root is auto-loaded by the harness, so knowledge files assume it is already
in context and do not repeat it. `docs/agent-guide.md` is **not** auto-loaded; the index has an
Always row for it.

## Writing rules

- One topic per file; a file answers one question or one task family.
- No survey documents spanning unrelated topics.
- No domain detail in `AGENTS.md` when it can live here; no rule text here when `docs/` or
  `packaging/` already owns it — link instead.
- Prefer a table row over prose; keep files under about 80 lines.
- Keep `AGENTS.md` the smallest auto-loaded text in the repo: `wc -c AGENTS.md` before committing a
  doc change.
- Personal absolute paths (`/mnt/ssd4/...`) are allowed only here and are always labelled as
  belonging to this machine.

## Maintenance triggers

- Work produces a reusable local fact that no upstream doc owns → write it here and add an index row.
- An upstream doc changes something this folder describes (build flags, workflow inputs, spec rows) →
  fix or delete the local copy in the same change; a stale local recipe is worse than none.
- A branch is merged upstream or abandoned → update or remove `branch/<name>.md`; do not keep a
  second source for merged state.
- A knowledge file does not show up in `git status` → its folder name collides with the repo
  `.gitignore` (`build/` matched `ai-knowledge/build/`). Rename the folder; do not edit upstream's
  `.gitignore` for a fork-local file. Verify with `git check-ignore -v <file>`.

## Check questions

- Does `index.md` lead straight to the smallest matching file?
- Is any file loaded whose content `docs/` or `packaging/` already owns?
- Is every knowledge file attributable to a single question or task family?
- Would any of this text belong in an upstream pull request? If not, it must stay here.
