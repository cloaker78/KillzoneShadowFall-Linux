/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Linux compatibility definitions for the Killzone Win32-typed hook headers
 * (src/kzsf_*_win.h) and src/probe.c. Keeps the Windows and Linux Killzone
 * hook implementations unified without duplicating game-specific logic. */
#ifndef KZSF_LINUX_CTX_H
#define KZSF_LINUX_CTX_H

#ifndef _WIN32

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <pthread.h>
#include <time.h>

typedef uint32_t DWORD;
typedef uint64_t DWORD64;
typedef uint64_t ULONGLONG;
typedef int32_t LONG;
typedef unsigned char BOOLEAN;

typedef struct {
    uint64_t Low;
    int64_t High;
} M128A;

typedef struct {
    DWORD EFlags;
    DWORD64 Rax;
    DWORD64 Rcx;
    DWORD64 Rdx;
    DWORD64 Rbx;
    DWORD64 Rsp;
    DWORD64 Rbp;
    DWORD64 Rsi;
    DWORD64 Rdi;
    DWORD64 R8;
    DWORD64 R9;
    DWORD64 R10;
    DWORD64 R11;
    DWORD64 R12;
    DWORD64 R13;
    DWORD64 R14;
    DWORD64 R15;
    DWORD64 Rip;
    M128A Xmm0;
    M128A Xmm1;
    M128A Xmm2;
    M128A Xmm3;
    M128A Xmm4;
    M128A Xmm5;
    M128A Xmm6;
    M128A Xmm7;
    M128A Xmm8;
    M128A Xmm9;
    M128A Xmm10;
    M128A Xmm11;
    M128A Xmm12;
    M128A Xmm13;
    M128A Xmm14;
    M128A Xmm15;
} CONTEXT;

/* SRWLOCK mapped to pthread_mutex_t: TryAcquireSRWLockExclusive returns nonzero
 * on acquisition and 0 if already held, matching Win32 BOOLEAN semantics. */
typedef pthread_mutex_t SRWLOCK;
#define SRWLOCK_INIT PTHREAD_MUTEX_INITIALIZER

static inline void AcquireSRWLockExclusive(SRWLOCK *lock) {
    pthread_mutex_lock(lock);
}

static inline BOOLEAN TryAcquireSRWLockExclusive(SRWLOCK *lock) {
    return pthread_mutex_trylock(lock) == 0 ? 1 : 0;
}

static inline void ReleaseSRWLockExclusive(SRWLOCK *lock) {
    pthread_mutex_unlock(lock);
}

static inline ULONGLONG GetTickCount64(void) {
    struct timespec ts;
#ifdef CLOCK_MONOTONIC
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
        return (ULONGLONG)ts.tv_sec * 1000ULL + (ULONGLONG)ts.tv_nsec / 1000000ULL;
    }
#endif
    if (timespec_get(&ts, TIME_UTC) == TIME_UTC) {
        return (ULONGLONG)ts.tv_sec * 1000ULL + (ULONGLONG)ts.tv_nsec / 1000000ULL;
    }
    return 0;
}

/* Win32 virtual key constants used by Killzone camera/model shortcuts. */
enum {
    VK_SHIFT   = 0x10,
    VK_CONTROL = 0x11,
    VK_PRIOR   = 0x21,
    VK_NEXT    = 0x22,
    VK_LEFT    = 0x25,
    VK_UP      = 0x26,
    VK_RIGHT   = 0x27,
    VK_DOWN    = 0x28,
    VK_F6      = 0x75,
    VK_F7      = 0x76,
    VK_F8      = 0x77,
    VK_F9      = 0x78,
    VK_F10     = 0x79,
};

#if defined(_GNU_SOURCE)
#include <ucontext.h>
#include <unistd.h>
#include <sys/syscall.h>

static inline unsigned long GetCurrentThreadId(void) {
    return (unsigned long)syscall(SYS_gettid);
}

/* Convert between Linux ucontext_t and Windows-layout CONTEXT.
 * Linux delivers SIGTRAP from INT3 (0xCC) with REG_RIP pointing 1 byte past
 * the 0xCC byte, whereas Windows EXCEPTION_BREAKPOINT delivers Rip pointing at
 * the 0xCC byte. Pass is_int3_trap=1 on SIGTRAP so Killzone breakpoint sites
 * match image + SITE identically on both platforms. */
static inline void kzsf_ucontext_to_context(const ucontext_t *uc, CONTEXT *ctx, int is_int3_trap) {
    const greg_t *g = uc->uc_mcontext.gregs;
    memset(ctx, 0, sizeof(*ctx));
    ctx->Rax = (DWORD64)g[REG_RAX];
    ctx->Rcx = (DWORD64)g[REG_RCX];
    ctx->Rdx = (DWORD64)g[REG_RDX];
    ctx->Rbx = (DWORD64)g[REG_RBX];
    ctx->Rsp = (DWORD64)g[REG_RSP];
    ctx->Rbp = (DWORD64)g[REG_RBP];
    ctx->Rsi = (DWORD64)g[REG_RSI];
    ctx->Rdi = (DWORD64)g[REG_RDI];
    ctx->R8  = (DWORD64)g[REG_R8];
    ctx->R9  = (DWORD64)g[REG_R9];
    ctx->R10 = (DWORD64)g[REG_R10];
    ctx->R11 = (DWORD64)g[REG_R11];
    ctx->R12 = (DWORD64)g[REG_R12];
    ctx->R13 = (DWORD64)g[REG_R13];
    ctx->R14 = (DWORD64)g[REG_R14];
    ctx->R15 = (DWORD64)g[REG_R15];
    ctx->EFlags = (DWORD)g[REG_EFL];
    ctx->Rip = (DWORD64)g[REG_RIP] - (is_int3_trap ? 1ULL : 0ULL);
    if (uc->uc_mcontext.fpregs) {
        M128A *xmms[16] = {
            &ctx->Xmm0, &ctx->Xmm1, &ctx->Xmm2, &ctx->Xmm3,
            &ctx->Xmm4, &ctx->Xmm5, &ctx->Xmm6, &ctx->Xmm7,
            &ctx->Xmm8, &ctx->Xmm9, &ctx->Xmm10, &ctx->Xmm11,
            &ctx->Xmm12, &ctx->Xmm13, &ctx->Xmm14, &ctx->Xmm15,
        };
        for (int i = 0; i < 16; ++i) {
            memcpy(xmms[i], &uc->uc_mcontext.fpregs->_xmm[i], sizeof(M128A));
        }
    }
}

static inline void kzsf_context_to_ucontext(const CONTEXT *ctx, ucontext_t *uc) {
    greg_t *g = uc->uc_mcontext.gregs;
    g[REG_RAX] = (greg_t)ctx->Rax;
    g[REG_RCX] = (greg_t)ctx->Rcx;
    g[REG_RDX] = (greg_t)ctx->Rdx;
    g[REG_RBX] = (greg_t)ctx->Rbx;
    g[REG_RSP] = (greg_t)ctx->Rsp;
    g[REG_RBP] = (greg_t)ctx->Rbp;
    g[REG_RSI] = (greg_t)ctx->Rsi;
    g[REG_RDI] = (greg_t)ctx->Rdi;
    g[REG_R8]  = (greg_t)ctx->R8;
    g[REG_R9]  = (greg_t)ctx->R9;
    g[REG_R10] = (greg_t)ctx->R10;
    g[REG_R11] = (greg_t)ctx->R11;
    g[REG_R12] = (greg_t)ctx->R12;
    g[REG_R13] = (greg_t)ctx->R13;
    g[REG_R14] = (greg_t)ctx->R14;
    g[REG_R15] = (greg_t)ctx->R15;
    g[REG_EFL] = (greg_t)ctx->EFlags;
    g[REG_RIP] = (greg_t)ctx->Rip;
    if (uc->uc_mcontext.fpregs) {
        const M128A *xmms[16] = {
            &ctx->Xmm0, &ctx->Xmm1, &ctx->Xmm2, &ctx->Xmm3,
            &ctx->Xmm4, &ctx->Xmm5, &ctx->Xmm6, &ctx->Xmm7,
            &ctx->Xmm8, &ctx->Xmm9, &ctx->Xmm10, &ctx->Xmm11,
            &ctx->Xmm12, &ctx->Xmm13, &ctx->Xmm14, &ctx->Xmm15,
        };
        for (int i = 0; i < 16; ++i) {
            memcpy(&uc->uc_mcontext.fpregs->_xmm[i], xmms[i], sizeof(M128A));
        }
    }
}
#endif /* _GNU_SOURCE */

#endif /* !_WIN32 */
#endif /* KZSF_LINUX_CTX_H */
