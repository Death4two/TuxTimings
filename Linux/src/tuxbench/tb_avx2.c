// SPDX-License-Identifier: GPL-2.0
/*
 * tb_avx2.c — AVX2 streaming-read kernel for tuxbench.
 *
 * This is the ONLY translation unit built with -mavx2 (see Makefile).
 * Everything here may be vectorised by the compiler, so every function in
 * this file must only be called between kernel_fpu_begin() and
 * kernel_fpu_end(). Keep this file minimal.
 */

#include <linux/types.h>
#include "tb_avx2.h"

/* 4×u64 = 256 bits, unaligned-safe */
typedef unsigned long long v4u64 __attribute__((vector_size(32), aligned(1)));

noinline void tb_avx2_xor_read(const void *buf, size_t bytes, u64 acc[32])
{
    const char *p    = buf;
    const char *stop = p + (bytes & ~255UL);
    v4u64 s0, s1, s2, s3, s4, s5, s6, s7;

    __builtin_memcpy(&s0, &acc[0],  32);
    __builtin_memcpy(&s1, &acc[4],  32);
    __builtin_memcpy(&s2, &acc[8],  32);
    __builtin_memcpy(&s3, &acc[12], 32);
    __builtin_memcpy(&s4, &acc[16], 32);
    __builtin_memcpy(&s5, &acc[20], 32);
    __builtin_memcpy(&s6, &acc[24], 32);
    __builtin_memcpy(&s7, &acc[28], 32);

    for (; p < stop; p += 256) {
        s0 ^= *(const v4u64 *)(p +   0);
        s1 ^= *(const v4u64 *)(p +  32);
        s2 ^= *(const v4u64 *)(p +  64);
        s3 ^= *(const v4u64 *)(p +  96);
        s4 ^= *(const v4u64 *)(p + 128);
        s5 ^= *(const v4u64 *)(p + 160);
        s6 ^= *(const v4u64 *)(p + 192);
        s7 ^= *(const v4u64 *)(p + 224);
    }

    __builtin_memcpy(&acc[0],  &s0, 32);
    __builtin_memcpy(&acc[4],  &s1, 32);
    __builtin_memcpy(&acc[8],  &s2, 32);
    __builtin_memcpy(&acc[12], &s3, 32);
    __builtin_memcpy(&acc[16], &s4, 32);
    __builtin_memcpy(&acc[20], &s5, 32);
    __builtin_memcpy(&acc[24], &s6, 32);
    __builtin_memcpy(&acc[28], &s7, 32);
}
