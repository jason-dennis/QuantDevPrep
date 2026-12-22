// Tells the processor that this thread is waiting in a short loop.
// This saves energy and leaves more room for the other thread on the same core.
#pragma once

inline void cpu_relax() {
#if defined(__x86_64__) || defined(__i386__)
    __builtin_ia32_pause();
#elif defined(__aarch64__) || defined(__arm__)
    __asm__ __volatile__("yield");
#endif
}
