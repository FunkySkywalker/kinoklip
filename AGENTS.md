# Kinoklip — agent entry point (this checkout)

This checkout is the **fork** `FunkySkywalker/kinoklip` (remote `origin`); the project itself is
`SeniorMatt/kinoklip` (remote `upstream`, its push URL is deliberately broken).

Read in this order, then stop:

1. `docs/agent-guide.md` — owns every hard rule and the working method. Never restate it here.
2. `ai-knowledge/index.md` — routes the facts that live only in this checkout: how I build and
   install the Flatpak here, what my own branch changes, measured grading numbers for my footage.
3. `docs/building.md` and `packaging/linux/readme.md` — own the upstream build system
   (Arch container, AppImage, Nix, the Flatpak workflow and its publishing).

Machine-specific commands, personal paths and fork state go in `ai-knowledge/` only, never into
`docs/`, `packaging/` or this file. Nothing under `ai-knowledge/` (and no `AGENTS.md`) belongs in
an upstream pull request.

# MCP Usage HARD RULES

- use for linting
- use for refactoring
- use for code completion
- use for code search
