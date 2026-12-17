// Helpers shared by the HLE modules that call the game's own functions from host code (custom_colours, weapon_transmog).
//
// x86-64: the game's code runs natively, so a game function is called through a SysV function pointer.
// Recompiled build (arm64): a game function is called through the guest context of the hook or host function that is running
// (rt::call_guest); outside one there is no guest stack to call on, and the call is skipped with a log line.
#pragma once

#include <cstdint>
#include <cstdio>

#include <unistd.h>
#ifdef __APPLE__
#include <mach/mach.h>
#include <mach/mach_vm.h>
#else
#include <sys/uio.h>

#include <cerrno>
#endif

#include "loader/hle.h"
#ifndef __x86_64__
#include "dcp_dispatch.h"
#include "dcp_guest.h"
#endif

namespace dcp::hle {

template <class T> using GuestU64 = uint64_t;

// Calls the game function at `fn` with integer / pointer arguments; returns its rax (0 when skipped).
template <class... A> uint64_t game_call(const char* who, uint64_t fn, A... a) {
#ifdef __x86_64__
    (void)who;
    using F = DCP_SYSV uint64_t (*)(GuestU64<A>...);
    return reinterpret_cast<F>(fn)(uint64_t(a)...);
#else
    if (!rt::g_current_ctx) {
        std::fprintf(stderr, "%s: game call %llx outside a hook; skipped\n", who, (unsigned long long)fn);
        return 0;
    }
    return rt::call_guest(fn, uint64_t(a)...);
#endif
}

#ifndef __x86_64__
// Makes a site hook's context the one game_call uses while the hook runs (host functions get it from their thunk).
struct GuestScope {
    rt::Ctx* prev;
    explicit GuestScope(rt::Ctx* c) : prev(rt::g_current_ctx) { rt::g_current_ctx = c; }
    ~GuestScope() { rt::g_current_ctx = prev; }
    GuestScope(const GuestScope&) = delete;
    GuestScope& operator=(const GuestScope&) = delete;
};
#endif

// Every page of [a, a+n) mapped and readable, probed through the kernel (which fails instead of faulting).
inline bool readable_range(uint64_t a, size_t n) {
#ifdef __APPLE__
    const uint64_t page = uint64_t(sysconf(_SC_PAGESIZE));  // 16 KiB on Apple Silicon
    for (uint64_t x = a & ~(page - 1); x < a + n; x += page) {
        uint8_t b;
        mach_vm_size_t got = 0;
        if (mach_vm_read_overwrite(mach_task_self(), x < a ? a : x, 1, reinterpret_cast<mach_vm_address_t>(&b), &got) != KERN_SUCCESS ||
            got != 1)
            return false;
    }
    return true;
#else
    // process_vm_readv on ourselves stops with a short count at the first unreadable page (same probe as render/backend.cpp)
    constexpr uint64_t kPage = 4096;
    uint8_t sink[64];
    iovec local[64], remote[64];
    int k = 0;
    for (uint64_t x = a & ~(kPage - 1); x < a + n && k < 64; x += kPage, ++k) {
        local[k] = {&sink[k], 1};
        remote[k] = {reinterpret_cast<void*>(x < a ? a : x), 1};
    }
    ssize_t r = process_vm_readv(getpid(), local, unsigned(k), remote, unsigned(k), 0);
    if (r < 0 && (errno == ENOSYS || errno == EPERM)) return true;  // syscall filtered (some sandboxes): assume mapped
    return r == k;
#endif
}

}  // namespace dcp::hle
