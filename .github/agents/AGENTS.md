# Agents General Rules

## Planning and Implementation Agents
- `planning-loop` coordinates the examination and revision of plans in the `/plans` directory.
- `implementation-loop` coordinates the implementation of plans in the `/plans` directory by writing `C++` code.
  - Implementors should avoid making calls to other scripting languages such as Node.js, Perl, Ruby, or PHP. Use `bash` commands when possible.
  - Fail-over to Python as a last resort. Python should never be used in place of built-in create and edit tools. `grep`, `awk`, and `sed` are preferred for more complex text processing. Do not run Python versions older than `3.11`.

### Python Execution & Linting Rules (WSL)
- **Never** run an ad-hoc or newly generated Python script directly with `python3 script.py` or `python3 -c "..."`.
- **Always** chain a pre-execution syntax and undefined-variable check using `&&` so broken scripts fail before running:
  - For files: `ruff check --select=E9,F script.py && python3 script.py`
  - For inline/heredoc scripts:
    ```bash
    script=$(cat << 'EOF'
    # your python code here
    EOF
    )
    ruff check --select=E9,F --stdin-filename script.py - <<< "$script" && python3 - <<< "$script"
    ```
- If `ruff` is not installed in the active virtual environment, fall back to Python's built-in compiler check: `python3 -m py_compile script.py && python3 script.py`.
- If the check fails, fix the reported syntax or `NameError` issues before attempting execution again.
- Never assume that a Python script will run successfully. Always monitor for errors and handle them appropriately. Cancel script execution immediately if any errors are detected.

## Scratch Files and Command Output
- Agents must not write files to `/tmp` or to any other location outside the repository.
- Filter long command output directly instead of saving it to a file. For example, pipe build or test output through `grep`, `tail`, or `head`.
- When a log must be kept, write it to a `logs/` subdirectory of the build directory being used, such as `build/logs/` or `build-asan/logs/`. Build directories are ignored by Git and are disposable.
- Do not create scratch source trees, scratch builds, or helper scripts outside the repository. Use a disposable build directory, such as `build-scratch/`, for comparison builds.
- Delete any scratch log or build directory that an agent created before the agent finishes its task.
