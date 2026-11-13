# .claude for NAGARA

Project configuration for Claude Code sessions in this repository.

| Folder | What it is |
|---|---|
| `agents/` | 29 specialist roles adapted from [Claude Code Game Studios](https://github.com/Donchitos/Claude-Code-Game-Studios) v1.3.0 (MIT, see `LICENSE-Claude-Code-Game-Studios.txt`). Each begins with a NAGARA note; models are set to `inherit`. |
| `rules/` | Path-scoped rules written for NAGARA's folders, adapted from that framework's rules. |

## Deliberately not installed from the framework

- **Hooks, `settings.json`, status line:** they run shell scripts on every action and change permissions. Not installed without the owner's decision.
- **The 79 slash-command skills:** they depend on the framework's own folders (`design/gdd`, `production/`, `project.yaml`) and helper scripts, which this project does not use.
- **Godot, Unity, networking, live-ops, community, analytics, localisation, release, devops and security roles:** not relevant to a single-player offline Unreal prototype yet.

The untouched clone is in `Downloads/Claude-Code-Game-Studios-clone/` (git-ignored).
