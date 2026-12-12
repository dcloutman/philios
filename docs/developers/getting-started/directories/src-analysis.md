# `src/analysis/`

The `src/analysis/` directory holds the checks that run after parsing and before execution. These checks find errors that the grammar alone cannot detect, such as an undefined name or a value of the wrong type. Running them first means that a program with such an error never starts. The directory currently contains one component, the semantic analyzer.

## Related Pages
- Parent directory: [`src/`](src.md)
- Subdirectory: [`src/analysis/semantic_analyzer/`](src-analysis-semantic_analyzer.md)
- [Directory Structure](../directory-structure.md)
