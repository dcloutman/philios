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

## Scratch Files and Command Output
- **Never** write files to `/tmp` or to any other location outside the repository.
- Filter long command output directly instead of saving it to a file. For example, pipe build or test output through `grep`, `tail`, or `head`.
- When a log must be kept, write it to `build/logs/` or `build-asan/logs/`. Build directories are ignored by Git and are disposable.
- Do not create scratch source trees, scratch builds, or helper scripts outside the repository. Use a disposable build directory, such as `build-scratch/`, for comparison builds.
- Delete any scratch log or build directory that an agent created before the agent finishes its task.
