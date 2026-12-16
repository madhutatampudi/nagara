---
name: game-repo-agent-instructions
description: Use when creating or improving CLAUDE.md / AGENTS.md (agent instruction files) for a game project in Godot, Unity, Unreal or a custom engine. Provides a template grounded in what game devs report works - concise rules, verify commands, engine gotchas memory, ID rules, spend rules.
---

# CLAUDE.md / AGENTS.md for a game repo

AGENTS.md is a plain-Markdown open convention: no schema, root file, nearest nested file wins ([agents.md](https://agents.md/); repo: [openai/agents.md](https://github.com/openai/agents.md)). Claude Code reads CLAUDE.md. Keep one as the source and have the other point to it.

What game devs report works:
- A **detailed architecture section** plus separate design `.md` files. "Without that it would constantly lose track of how things connect" ([r/ClaudeCode](https://www.reddit.com/r/ClaudeCode/comments/1ryqig5/gamedev_with_claude_code_a_postmortem/)).
- But move procedures into skills: Claude Code loads a skill body only when it's used, whereas CLAUDE.md is always loaded ([Claude Code docs](https://code.claude.com/docs/en/skills)).
- A **verify command** the agent must run, plus a stop hook ([r/aigamedev](https://www.reddit.com/r/aigamedev/comments/1w40kg0/187_billion_tokens_1181_commits_6_months_so_far/)).
- An **engine-gotchas memory file** (same post).
- **ID rule:** "Never write your own ids. Always use uuidgen" ([HN](https://news.ycombinator.com/item?id=47146712)).
- **Spend rule:** never spend credits without per-call permission (r/aigamedev).

Use `templates/CLAUDE.md.template`. Fill in the bracketed parts; delete what doesn't apply. Aim for under about 150 lines.
