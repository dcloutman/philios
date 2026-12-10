# `.github/skills/`

The `.github/skills/` directory defines the slash commands that start each AI development loop. Each subdirectory holds one `SKILL.md` file that names the command and forwards its arguments to a custom agent. A skill is only an entry point. The agent that the skill calls defines the actual workflow. New slash commands belong here rather than in `.prompt.md` files.

## Related Pages
- Parent directory: [`.github/`](github.md)
- Subdirectory: [`.github/skills/implementation-loop/`](github-skills-implementation-loop.md)
- Subdirectory: [`.github/skills/optimization-loop/`](github-skills-optimization-loop.md)
- Subdirectory: [`.github/skills/planning-loop/`](github-skills-planning-loop.md)
- [Directory Structure](../directory-structure.md)
