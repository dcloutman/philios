// T5-WHILE-3: a nonterminating `while` loop ends by SIGINT with the default OS behavior (plan
// 0005 sections 2.2, 4.7, 6.2, 9.5). The interpreter installs no signal handler and no interrupt
// flag and does not change the SIGINT disposition, so the child that runs it is terminated by the
// signal.
//
// Registered as its own ctest entry with a TIMEOUT of 10 seconds through
// PHILIOS_TWHILE3_TEST_CASE; the TEST_CASE name below must equal that variable's value exactly.
// The `[.]` tag hides the case from the `philios_tests` entry, which runs without that timeout.
//
// Test-only `_exit` exception, as in terminal_device_test.cpp: the forked child ends every path
// with `_exit`, so it never runs the parent's atexit handlers or LeakSanitizer's exit-time check,
// never flushes duplicated stdio buffers, and never returns or unwinds into Catch2. The test
// process is single-threaded when it forks. POSIX calls here are test code; T-BUILD-6 scans only
// src/.

#include "cli/cli.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cerrno>
#include <csignal>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace philios::test {
namespace {

/// The child's exit status when its setup fails before the interpreter runs.
constexpr int kChildSetupFailed = 120;

/// The program: write `started` and a newline, then loop forever.
constexpr std::string_view kLoopingProgram = "function main():\n"
                                             "    echo(\"started\\n\")\n"
                                             "    while true:\n"
                                             "        pass\n";

/// The bytes that show the interpreter has entered the loop.
constexpr std::string_view kStartedLine = "started\n";

/// Closes @p descriptor if it is valid, ignoring errors.
void closeQuietly(int descriptor) noexcept;

/// @brief Owns one file descriptor in the parent and closes it on destruction.
class Descriptor final {
public:
    /// @param descriptor The descriptor to own, or -1 for none.
    explicit Descriptor(int descriptor) noexcept;

    /// Closes the owned descriptor, if any.
    ~Descriptor();

    Descriptor(const Descriptor&) = delete;
    Descriptor& operator=(const Descriptor&) = delete;
    Descriptor(Descriptor&&) = delete;
    Descriptor& operator=(Descriptor&&) = delete;

    /// @return The owned descriptor, or -1 after reset().
    [[nodiscard]] int get() const noexcept;

    /// Closes the owned descriptor now; get() returns -1 afterward.
    void reset() noexcept;

private:
    int descriptor_;
};

/// @brief A fresh `mkdtemp` directory holding `main.phil`; both are removed on destruction.
class TemporaryProject final {
public:
    /// Creates the directory and writes @p source to `main.phil` in it. On any failure, path()
    /// is empty or written() is false.
    explicit TemporaryProject(std::string_view source);

    /// Removes `main.phil` and the directory, ignoring errors.
    ~TemporaryProject();

    TemporaryProject(const TemporaryProject&) = delete;
    TemporaryProject& operator=(const TemporaryProject&) = delete;
    TemporaryProject(TemporaryProject&&) = delete;
    TemporaryProject& operator=(TemporaryProject&&) = delete;

    /// @return The directory path, or empty if it could not be created.
    [[nodiscard]] const std::string& path() const noexcept;

    /// @return True if `main.phil` holds the whole source.
    [[nodiscard]] bool written() const noexcept;

private:
    std::string path_;
    std::string mainPhilPath_;
    bool written_ = false;
};

/// @brief The child's work after `fork`: route stdout to @p pipeWrite, change into
///        @p directory, set the SIGINT disposition to SIG_DFL and unblock it, then run the
///        interpreter on `main.phil`.
/// @return The interpreter's exit status, or kChildSetupFailed if setup fails. Never calls
///         Catch2.
[[nodiscard]] int runChild(int pipeRead, int pipeWrite, const std::string& directory);

/// @brief Reads from @p descriptor (retrying EINTR) until @p text has been read or end of file.
/// @return Every byte read.
[[nodiscard]] std::string readUntil(int descriptor, std::string_view text);

/// @brief Reads @p descriptor to end of file (retrying EINTR).
/// @return Every byte read.
[[nodiscard]] std::string readToEnd(int descriptor);

/// @brief Waits for @p child (retrying EINTR).
/// @return The wait status, or no value if `waitpid` fails.
[[nodiscard]] std::optional<int> waitForChild(pid_t child);

void closeQuietly(int descriptor) noexcept {
    if (descriptor >= 0) {
        [[maybe_unused]] const int result = ::close(descriptor);
    }
}

Descriptor::Descriptor(int descriptor) noexcept : descriptor_(descriptor) {}

Descriptor::~Descriptor() {
    closeQuietly(descriptor_);
}

[[nodiscard]] int Descriptor::get() const noexcept {
    return descriptor_;
}

void Descriptor::reset() noexcept {
    closeQuietly(std::exchange(descriptor_, -1));
}

TemporaryProject::TemporaryProject(std::string_view source) {
    std::string pattern = "t5-while3-XXXXXX";
    if (::mkdtemp(pattern.data()) == nullptr) {
        return;
    }

    path_ = pattern;
    mainPhilPath_ = path_ + "/main.phil";
    const int descriptor =
        ::open(mainPhilPath_.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (descriptor < 0) {
        return;
    }

    std::size_t written = 0;
    while (written != source.size()) {
        const ssize_t result =
            ::write(descriptor, source.data() + written, source.size() - written);
        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }
            closeQuietly(descriptor);
            return;
        }
        written += static_cast<std::size_t>(result);
    }

    closeQuietly(descriptor);
    written_ = true;
}

TemporaryProject::~TemporaryProject() {
    if (!path_.empty()) {
        [[maybe_unused]] const int unlinked = ::unlink(mainPhilPath_.c_str());
        [[maybe_unused]] const int removed = ::rmdir(path_.c_str());
    }
}

[[nodiscard]] const std::string& TemporaryProject::path() const noexcept {
    return path_;
}

[[nodiscard]] bool TemporaryProject::written() const noexcept {
    return written_;
}

[[nodiscard]] int runChild(int pipeRead, int pipeWrite, const std::string& directory) {
    closeQuietly(pipeRead);
    if (::dup2(pipeWrite, STDOUT_FILENO) < 0) {
        closeQuietly(pipeWrite);
        return kChildSetupFailed;
    }
    closeQuietly(pipeWrite);

    if (::chdir(directory.c_str()) != 0) {
        return kChildSetupFailed;
    }

    struct sigaction action {};
    action.sa_handler = SIG_DFL;
    if (::sigemptyset(&action.sa_mask) != 0) {
        return kChildSetupFailed;
    }
    action.sa_flags = 0;
    if (::sigaction(SIGINT, &action, nullptr) != 0) {
        return kChildSetupFailed;
    }

    sigset_t signalsToUnblock {};
    if (::sigemptyset(&signalsToUnblock) != 0 || ::sigaddset(&signalsToUnblock, SIGINT) != 0) {
        return kChildSetupFailed;
    }
    if (::sigprocmask(SIG_UNBLOCK, &signalsToUnblock, nullptr) != 0) {
        return kChildSetupFailed;
    }

    return runTopLevel([]() { return runCli(1); });
}

[[nodiscard]] std::string readUntil(int descriptor, std::string_view text) {
    std::string bytes;
    std::array<char, 4096> buffer{};
    while (bytes.find(text) == std::string::npos) {
        const ssize_t result = ::read(descriptor, buffer.data(), buffer.size());
        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }
        if (result == 0) {
            break;
        }
        bytes.append(buffer.data(), static_cast<std::size_t>(result));
    }
    return bytes;
}

[[nodiscard]] std::string readToEnd(int descriptor) {
    std::string bytes;
    std::array<char, 4096> buffer{};
    for (;;) {
        const ssize_t result = ::read(descriptor, buffer.data(), buffer.size());
        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }
        if (result == 0) {
            break;
        }
        bytes.append(buffer.data(), static_cast<std::size_t>(result));
    }
    return bytes;
}

[[nodiscard]] std::optional<int> waitForChild(pid_t child) {
    int status = 0;
    pid_t waited = -1;
    do {
        waited = ::waitpid(child, &status, 0);
    } while (waited < 0 && errno == EINTR);
    if (waited != child) {
        return std::nullopt;
    }
    return status;
}

} // namespace

TEST_CASE("T5-WHILE-3 a nonterminating while loop ends by SIGINT", "[.]") {
    TemporaryProject project(kLoopingProgram);
    REQUIRE_FALSE(project.path().empty());
    REQUIRE(project.written());

    std::array<int, 2> pipeEnds{-1, -1};
    REQUIRE(::pipe(pipeEnds.data()) == 0);
    Descriptor readEnd(pipeEnds[0]);
    Descriptor writeEnd(pipeEnds[1]);

    const pid_t child = ::fork();
    REQUIRE(child >= 0);
    if (child == 0) {
        int code = kChildSetupFailed;
        try {
            code = runChild(readEnd.get(), writeEnd.get(), project.path());
        } catch (...) {
            code = kChildSetupFailed;
        }
        ::_exit(code);
    }

    // The parent closes its write end, reads `started`, sends SIGINT, drains the pipe, and waits.
    writeEnd.reset();
    std::string captured = readUntil(readEnd.get(), kStartedLine);
    const bool started = captured.find(kStartedLine) != std::string::npos;
    if (started) {
        CHECK(::kill(child, SIGINT) == 0);
    }
    captured += readToEnd(readEnd.get());
    const std::optional<int> status = waitForChild(child);
    if (!status.has_value()) {
        FAIL_CHECK("waitpid failed");
        return;
    }
    const int waitStatus = status.value();

    INFO("child stdout: " << captured);
    CHECK(started);
    CHECK(captured == kStartedLine);
    REQUIRE(WIFSIGNALED(waitStatus));
    CHECK(WTERMSIG(waitStatus) == SIGINT);
}

} // namespace philios::test
