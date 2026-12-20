#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

/*
 * Small size-class allocator for C++ new/delete.
 *
 * The PSn00bSDK malloc is a first-fit allocator over a single free list.
 * Scene loading creates and destroys thousands of small objects, which
 * fragments that list badly and turns every malloc into a long linear scan
 * (several seconds of load time on the 33 MHz RISC).  Small allocations are
 * therefore satisfied from per-size free lists carved out of 16 KB bump
 * chunks; only allocations above kMaxSmall reach malloc().
 */

namespace {

const unsigned kStep = 16;
const unsigned kMaxSmall = 2048;
const unsigned kClasses = kMaxSmall / kStep; /* 128 */
const unsigned kChunk = 16384;

void* g_free[kClasses];
uint8_t* g_bump = 0;
unsigned g_bump_left = 0;

void* carve_small(unsigned cls)
{
    unsigned payload = (cls + 1) * kStep;
    unsigned bsz = payload + 8;
    if (g_bump_left < bsz) {
        uint8_t* p = (uint8_t*)malloc(kChunk);
        if (!p) return 0;
        g_bump = p;
        g_bump_left = kChunk;
    }
    uint8_t* blk = g_bump;
    g_bump += bsz;
    g_bump_left -= bsz;
    ((uint32_t*)blk)[1] = cls; /* header at payload - 4 */
    return blk + 8;
}

void* alloc_impl(size_t sz)
{
    if (sz == 0) sz = 1;
    if (sz <= kMaxSmall) {
        unsigned cls = (unsigned)((sz + kStep - 1) / kStep) - 1;
        void* p = g_free[cls];
        if (p) {
            g_free[cls] = *(void**)p;
            ((uint32_t*)p)[-1] = cls;
            return p;
        }
        return carve_small(cls);
    }
    uint8_t* blk = (uint8_t*)malloc(sz + 8);
    if (!blk) return 0;
    ((uint32_t*)blk)[1] = 0x80000000u | (uint32_t)sz;
    return blk + 8;
}

void free_impl(void* p)
{
    if (!p) return;
    uint32_t hdr = ((uint32_t*)p)[-1];
    if (hdr & 0x80000000u) {
        free((uint8_t*)p - 8);
        return;
    }
    unsigned cls = hdr;
    if (cls < kClasses) {
        *(void**)p = g_free[cls];
        g_free[cls] = p;
    }
}

} // namespace

void* operator new(size_t sz) { return alloc_impl(sz); }
void* operator new[](size_t sz) { return alloc_impl(sz); }
void operator delete(void* p) noexcept { free_impl(p); }
void operator delete[](void* p) noexcept { free_impl(p); }
void operator delete(void* p, size_t) noexcept { free_impl(p); }
void operator delete[](void* p, size_t) noexcept { free_impl(p); }
