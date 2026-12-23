# Agents General Rules

## Planning and Implementation Agents
- `planning-loop` coordinates the examination and revision of plans in the `/plans` directory.
- `implementation-loop` coordinates the implementation of plans in the `/plans` directory by writing `C++` code.
  - Implementors should never make calls to scripting languages such as Node.js, Perl, Ruby, or PHP. Use `bash` commands when possible for ad-hoc scripting.
  - Calling `printf` or `ex` instead of using built-in create tools is discouraged.
  - Fail-over to Python as a scripting language of **last resort**. Python should never be used in place of built-in create, read, search, and edit tools. `grep` and `sed` are preferred for more complex text processing. Do not run Python versions older than `3.11`.
- `optimization-loop` coordinates the optimization of C++ code.

## Python Usage Rules and Procedure

### Rules
**Never** run an ad-hoc Python script directly with raw calls to the `python3` command.
**Never** assume that a Python script will run successfully. Always monitor output, including `stderr`, for errors and handle them appropriately. Cancel script execution immediately if any errors are detected.

### Procedure
- You must write any ad-hoc Python scripts to the `build-scratch/python-scripts` directory and retain them after the task is complete.
- All ad-hoc Python scripts must be linted using `ruff` before execution.
  - If `ruff` reports errors, fix the reported syntax or `NameError` issues before attempting execution again.
- Run the script with `python3 <script-path>` only after `ruff` reports no errors.

## Building and Testing Philios
Use `.github/scripts/philios-build-all` to configure, build, and test Philios. Do not run `cmake` and `ctest` separately for routine verification, and do not read the full build or test logs unless the summary is insufficient.

- The script builds the `debug` (`build`), `release` (`build-release`), and `asan` (`build-asan`) variants. Name one or more variants to build only those variants.
- The script prints progress to standard error and one JSON summary to standard output. Read the JSON summary instead of the logs.
- The exit status is 0 only when every selected variant configures, builds without compiler warnings, passes its tests, and reports no sanitizer errors. The exit status is 1 when any check fails and 2 for a usage error.
- Each variant in the summary lists its configure, build, and test status, test counts, `failed_tests`, `not_run_tests`, build `errors`, compiler `warnings`, and `sanitizer_reports`. Each list shows at most 20 lines, and its count field gives the full total.
- A skipped test does not change the exit status. Check `not_run_tests` when a task requires that no test was skipped.
- Use `-R <regex>` to run selected tests while iterating. Use a run without `-R` for final verification, because only a full run satisfies a requirement for a full `ctest` run in each build.
- Use `--clean` when the summary must include warnings from every file. An incremental build does not recompile unchanged files, so it does not repeat their warnings.
- Use `--no-tests` to configure and build without testing, for example `.github/scripts/philios-build-all --no-tests release` before a benchmark.
- Full logs are written to `build-scratch/philios-build-all/`. Open a log only to investigate a failure that the summary does not explain. The script overwrites these logs on each run.
- Run `.github/scripts/philios-build-all --help` for every option.

### Sorting clang-tidy Findings
Use `.github/scripts/philios-sort-clang-tidy-output` whenever a build reports `clang-tidy` findings. A `clang-tidy` finding is an error or warning tagged with a check name, such as `[bugprone-narrowing-conversions]`. Do not read or filter the build logs by hand to collect these findings.

- With no arguments, the script reads the build logs from the last `philios-build-all` run. You can also pass log files or pipe `clang-tidy` output to it.
- The script prints one JSON summary. It removes duplicate findings, ignores compiler diagnostics such as `[-Wshadow]`, and groups the findings by check and then by file in line order. It also keeps up to 5 notes for each finding.
- Use `--base HEAD --new-only` to list only the findings on lines that the uncommitted work added or changed. Agents do not commit, so `HEAD` is the state before the current work. Use another commit with `--base` when a task names one.
- The exit status is 0 when no finding is listed, 1 when at least one finding is listed, and 2 for a usage error or a missing tool.
- The build stops at the first files that fail `clang-tidy`, so it may not report every finding. Run `philios-build-all` and this script again after each round of fixes.
- The script requires GNU `awk` 5.2.1 or later. If it exits with status 2 and reports that GNU `awk` is missing or too old, report the problem to the developer. Do not install software.
- Run `.github/scripts/philios-sort-clang-tidy-output --help` for every option.

## Checking Review Verdicts
Use `.github/scripts/philios-extract-verdicts` to read verdicts, open findings, and task progress from a plan's review documents. Do not read review documents or task records to decide whether a gate passes. Read those documents only when you need the text of a finding or a question.

- Pass the exact plan ID, such as `.github/scripts/philios-extract-verdicts --gate plan 0004`. Preserve leading zeroes.
- The script prints one JSON summary. It gives the latest round, verdict, and open finding counts for each review section and task, plus each task's progress fields.
- With `--gate NAME`, the summary ends with a `gate` object. Its `pass` field gives the decision, and its `reasons` list states each failed condition. Relay the `reasons` instead of paraphrasing the documents.
- The exit status is 0 when no gate is requested or the gate passes, 1 when the gate fails, and 2 for a usage error, an unknown plan, or a missing tool.
- Choose the gate that matches the workflow step.
  - `plan` checks that the plan is approved for implementation.
  - `task --task N` checks that task `N` passed its latest review with no open finding.
  - `tasks` checks that every task is implemented and passed its review.
  - `security` and `final` check the security review and the final code review.
  - `complete` checks the `tasks`, `security`, and `final` gates together.
- Run the script again after every review. Its result reflects only the documents as they were when it ran.
- For documents written by `philios-doc`, the summary's `format` fields are `"v1"`, and the open finding counts include every finding of the review that no later round has closed. Older documents are read with heuristics and have the format `"legacy"`.
- The script requires GNU `awk` 5.2.1 or later. If it exits with status 2 and reports that GNU `awk` is missing or too old, report the problem to the developer. Do not install software.
- Run `.github/scripts/philios-extract-verdicts --help` for every option.

## Writing Workflow Documents
Use `.github/scripts/philios-doc` to write the workflow documents of a plan: the plan, the grill record, the plan review, the task record, the architecture decisions, the implementation notes, and the code, security, and final code reviews. The script writes the parts of each document that other scripts read, such as headings, finding IDs, status rows, verdict lines, and progress fields. You write the prose.

- Never write or edit a line that the script writes. Change those lines only with its commands. Never create a workflow document with the edit tools.
- The script writes a `<!-- philios-doc: fill -->` line where you must write text. Replace each one with the edit tools. A review round cannot receive a verdict while one remains.
- Run `.github/scripts/philios-doc check <plan-id>` before you finish, and fix every problem it reports in the documents you write. `philios-doc <type> check <plan-id>` checks one document.
- Commands that take text read it from standard input. Always pass the text with a quoted here-document, such as `<<'EOF'`, so that the shell does not expand backquotes or `$`. Never pass Markdown text in a command argument.
- Records of fields have one `name: value` line per field. Indent continuation lines by two spaces. Separate several records with a line `---`. The script rejects unknown, missing, and duplicate fields.
- Every review finding has an ID, such as `P2.1` (plan review), `A1.3` (architecture review), `S2.2` (plan security review), `T3.2.1` (task 3, round 2, finding 1), `SEC1.4` (security review), or `FIN2.3` (final code review). Refer to findings by their IDs.
- A finding stays open until a later round of the same review records `Resolved` or `Withdrawn` for it. `start-round` lists every open finding in the new round's Earlier findings table. Record the status of each one with `set-status`.
- `set-verdict` closes a round, and refuses a Go that the review's rules forbid. Closed rounds are never changed.
- Documents of earlier plans that do not start with a `<!-- philios-doc: ... v1 -->` line are in an older format. The script does not change them. If you must write to one, stop and report it.
- The script exits with status 0 on success, 1 when it rejects the command or the input, and 2 for a usage error. Read its message, correct the command, and run it again.
- Run `.github/scripts/philios-doc --help` for every command and field.

For example, a plan reviewer adds two findings to its open round like this:

```bash
.github/scripts/philios-doc plan-review add-finding --section plan 0006 <<'EOF'
severity: High
title: The grammar of `class` bodies is missing
plan reference: Section 4.3
problem: The plan names the `class` keyword but gives no grammar for the body.
  Two implementers could accept different member orders.
recommendation: Add an EBNF rule for class bodies to Section 4.3.
---
severity: Low
title: Typo in the summary
plan reference: Section 1
problem: "constructer" is misspelled.
recommendation: Write "constructor".
EOF
```

## Scratch Files and Command Output
- **Never** write files to `/tmp` or to any other location outside the repository.
- Filter long command output directly instead of saving it to a file. For example, pipe build or test output through `grep`, `tail`, or `head`.
- When a log must be kept, write it to `build/logs/` or `build-asan/logs/`. Build directories are ignored by Git and are disposable.
- Do not create scratch source trees, scratch builds, or helper scripts outside the repository. Use a disposable build directory, such as `build-scratch/`, for comparison builds.
- Delete any scratch log or build directory that an agent created before the agent finishes its task.
