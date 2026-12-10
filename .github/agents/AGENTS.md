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

## Scratch Files and Command Output
- **Never** write files to `/tmp` or to any other location outside the repository.
- Filter long command output directly instead of saving it to a file. For example, pipe build or test output through `grep`, `tail`, or `head`.
- When a log must be kept, write it to `build/logs/` or `build-asan/logs/`. Build directories are ignored by Git and are disposable.
- Do not create scratch source trees, scratch builds, or helper scripts outside the repository. Use a disposable build directory, such as `build-scratch/`, for comparison builds.
- Delete any scratch log or build directory that an agent created before the agent finishes its task.
