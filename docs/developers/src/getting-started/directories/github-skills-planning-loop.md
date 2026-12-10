# `.github/skills/planning-loop/`

The `.github/skills/planning-loop/` directory defines the `/planning-loop` command. The command takes the exact file name stem of a plan in `plans/` and passes it to the `planning-loop` agent. That agent interviews the developer about open questions and revises the plan. It then runs the primary, architecture, and security reviews in order until each one approves the plan. The planning loop never writes interpreter code.

## Related Pages
- Parent directory: [`.github/skills/`](github-skills.md)
- [AI Usage](../ai-usage.md)
- [Directory Structure](../directory-structure.md)
