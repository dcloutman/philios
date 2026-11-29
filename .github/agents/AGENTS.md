# Agents General Rules

## Planning and Implementation Agents
- `planning-loop` coordinates the examination and revision of plans in the `/plans` directory.
- `implementation-loop` coordinates the implementation of plans in the `/plans` directory by writing `C++` code.
  - Implementors should avoid making calls to other scripting languages such as Node.js, Perl, Ruby, or PHP. Use `bash` commands when possible. Fail-over to Python as a last resort. Do not run Python versions older than `3.11`.

## Scratch Files and Command Output
- Agents must not write files to `/tmp` or to any other location outside the repository.
- Filter long command output directly instead of saving it to a file. For example, pipe build or test output through `grep`, `tail`, or `head`.
- When a log must be kept, write it to a `logs/` subdirectory of the build directory being used, such as `build/logs/` or `build-asan/logs/`. Build directories are ignored by Git and are disposable.
- Do not create scratch source trees, scratch builds, or helper scripts outside the repository. Use a disposable build directory, such as `build-scratch/`, for comparison builds.
- Delete any scratch log or build directory that an agent created before the agent finishes its task.
