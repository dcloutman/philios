# Getting Started: Required Tools

The following tools are required to develop `philios`:

- **`git`**
- **Bash** in a POSIX environment (Linux or WSL)
- **GCC 13+** (the supported compiler baseline)
- **`cmake`**
- **`clang-tidy` 18+**
- **Catch2 3.16.1** (test-only dependency, resolved by CMake)
- **Python 3.11+** (for AI loop helpers)
- **GNU `awk` 5.2.1+** (for the helper scripts in `.github/scripts`)

macOS includes BSD `awk`, which the helper scripts do not support. Install GNU `awk` with Homebrew by running `brew install gawk`, or upgrade an older version by running `brew update && brew upgrade gawk`. Homebrew installs the command as `gawk`. Make sure that `$(brew --prefix)/bin` is on your `PATH`.
