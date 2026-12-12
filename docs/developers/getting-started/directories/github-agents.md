# `.github/agents/`

The `.github/agents/` directory defines the custom AI agents that plan, implement, review, and optimize the interpreter. Each `.agent.md` file describes one agent's role, the tools it may use, and the documents it reads and writes. The planning agents refine plans in `plans/`. The implementation agents turn an approved plan into C++ code and tests. The `AGENTS.md` file in this directory sets general rules that every agent follows, such as limits on ad-hoc scripting.

## Related Pages
- Parent directory: [`.github/`](github.md)
- [AI Usage](../ai-usage.md)
- [Directory Structure](../directory-structure.md)
