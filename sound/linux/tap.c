// Process audio tapping on Linux.
//
// Real OS process audio tapping and muting (analogous to macOS Core Audio process taps) is NOT
// implemented in this Linux port spike: routing/muting an arbitrary PID's PipeWire stream tree
// requires PipeWire graph linking/policy management outside spike scope.
//
// Honest behavior:
// - When `pid > 0`: `open` is ALWAYS `false` and `error` is `ENOSYS` (38).
// - When `pid == 0`: pure in-memory ring buffer so `sound/tap/tap_tests.blood` can exercise
//   `sm_tap_put` / `sm_tap_read` / `sm_tap_state` with `open == false` and `error == 0`.
#define _POSIX_C_SOURCE 200809L
#include "sound_linux.h"

#include <errno.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define RING (1u << 16) // frames, power of two: > 1 s at 44.1 kHz

struct sm_tap {
    int32_t pid;
    bool mute;
    float *ring;
    uint64_t opened_ns;
    _Atomic int32_t error;
    _Alignas(128) _Atomic uint64_t written;
    _Atomic uint64_t sounded_ns;
    _Alignas(128) _Atomic uint64_t read;
};

static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

struct sm_tap *sm_tap_new(int32_t pid, bool mute) {
    size_t alloc_sz = (sizeof(struct sm_tap) + 127) / 128 * 128;
    struct sm_tap *t = aligned_alloc(128, alloc_sz);
    if (!t) return NULL;
    memset(t, 0, sizeof *t);
    t->ring = calloc(RING, 8);
    if (!t->ring) {
        free(t);
        return NULL;
    }
    t->pid = pid;
    t->mute = mute;
    t->opened_ns = now_ns();
    atomic_init(&t->error, pid > 0 ? ENOSYS : 0);
    return t;
}

void sm_tap_free(struct sm_tap *t) {
    if (!t) return;
    free(t->ring);
    free(t);
}

void sm_tap_put(struct sm_tap *t, const float *in, size_t samples) {
    if (!t || !in || samples < 2) return;
    uint64_t n = samples / 2;
    for (uint64_t i = 0; i < 2 * n; i++) {
        if (in[i] != 0.0f) {
            atomic_store_explicit(&t->sounded_ns, now_ns(), memory_order_relaxed);
            break;
        }
    }
    uint64_t written = atomic_load_explicit(&t->written, memory_order_relaxed);
    uint64_t room = RING - (written - atomic_load_explicit(&t->read, memory_order_acquire));
    if (n > room) n = room;
    uint64_t slot = written % RING;
    uint64_t piece = RING - slot < n ? RING - slot : n;
    memcpy(t->ring + 2 * slot, in, piece * 8);
    memcpy(t->ring, in + 2 * piece, (n - piece) * 8);
    atomic_store_explicit(&t->written, written + n, memory_order_release);
}

uint64_t sm_tap_read(struct sm_tap *t, float *out, size_t samples) {
    if (!t || !out || samples < 2) return 0;
    uint64_t read = atomic_load_explicit(&t->read, memory_order_relaxed);
    uint64_t written = atomic_load_explicit(&t->written, memory_order_acquire);
    uint64_t have = written - read;
    uint64_t n = samples / 2;
    if (n > have) n = have;
    if (n == 0) return 0;
    uint64_t slot = read % RING;
    uint64_t piece = RING - slot < n ? RING - slot : n;
    memcpy(out, t->ring + 2 * slot, piece * 8);
    memcpy(out + 2 * piece, t->ring, (n - piece) * 8);
    atomic_store_explicit(&t->read, read + n, memory_order_release);
    return n;
}

void sm_tap_state(struct sm_tap *t, struct sm_tap_state *out) {
    if (!t || !out) return;
    uint64_t now = now_ns();
    uint64_t read = atomic_load_explicit(&t->read, memory_order_relaxed);
    uint64_t written = atomic_load_explicit(&t->written, memory_order_acquire);
    uint64_t sounded = atomic_load_explicit(&t->sounded_ns, memory_order_relaxed);

    out->waiting = written >= read ? written - read : 0;
    out->quiet_ms = sounded ? (now >= sounded ? (now - sounded) / 1000000ull : 0) : UINT64_MAX;
    out->open_ms = now >= t->opened_ns ? (now - t->opened_ns) / 1000000ull : 0;
    out->open = false; // Real process tap is not implemented on Linux in this spike.
    out->error = (t->pid > 0) ? ENOSYS : atomic_load_explicit(&t->error, memory_order_relaxed);
}
