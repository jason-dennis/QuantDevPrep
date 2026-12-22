// Shared by test.h and bench.h: writes results as JSON lines to a file, so
// nothing the tested code prints can be mistaken for a result.
#pragma once
#include <fcntl.h>
#include <sys/resource.h>
#include <unistd.h>

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <string_view>

namespace qdp::detail {

inline int g_result_fd = -1;
inline std::mutex g_result_mutex;

inline void write_all(const char* data, std::size_t size) {
    while (size > 0) {
        const ssize_t n = ::write(g_result_fd, data, size);
        if (n <= 0) return;
        data += n;
        size -= static_cast<std::size_t>(n);
    }
}

// Written straight to the file, so earlier results survive a later crash.
inline void write_line(std::string line) {
    line += '\n';
    const std::lock_guard<std::mutex> lock(g_result_mutex);
    write_all(line.data(), line.size());
}

inline std::string json(std::string_view text, std::size_t limit = 4000) {
    std::string out = "\"";
    const bool cut = text.size() > limit;
    for (const char c : text.substr(0, limit)) {
        const auto u = static_cast<unsigned char>(c);
        if (c == '"' || c == '\\') {
            out += '\\';
            out += c;
        } else if (u < 0x20) {
            char buffer[8];
            std::snprintf(buffer, sizeof buffer, "\\u%04x", u);
            out += buffer;
        } else {
            out += c;
        }
    }
    if (cut) out += "...";
    return out + "\"";
}

inline bool open_results(const char* path) {
    g_result_fd = ::open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    return g_result_fd >= 0;
}

#ifndef QDP_SANITIZED
// Records the signal and exits. Without this, macOS writes a crash report for
// every crashing test. Sanitizer builds keep the sanitizer's own handlers.
extern "C" inline void qdp_on_signal(int signal) {
    char line[] = "{\"type\":\"signal\",\"signal\":00}\n";
    char* digits = line + sizeof line - 5;
    digits[0] = signal >= 10 ? static_cast<char>('0' + signal / 10) : ' ';
    digits[1] = static_cast<char>('0' + signal % 10);
    write_all(line, sizeof line - 1);
    ::_exit(128 + signal);
}
#endif

inline void prepare_process() {
    const rlimit no_core{0, 0};
    ::setrlimit(RLIMIT_CORE, &no_core);
    const rlimit file_size{64u << 20, 64u << 20};
    ::setrlimit(RLIMIT_FSIZE, &file_size);
#ifndef QDP_SANITIZED
    // A separate stack, so that stack overflow can be reported too.
    static char alternate_stack[64 * 1024];
    stack_t stack{};
    stack.ss_sp = alternate_stack;
    stack.ss_size = sizeof alternate_stack;
    ::sigaltstack(&stack, nullptr);
    struct sigaction action {};
    action.sa_handler = qdp_on_signal;
    action.sa_flags = SA_ONSTACK;
    for (const int s : {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT, SIGTRAP})
        ::sigaction(s, &action, nullptr);
#endif
}

}  // namespace qdp::detail
