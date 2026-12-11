/* SPDX-License-Identifier: GPL-2.0 */
#ifndef TB_AVX2_H
#define TB_AVX2_H

#include <linux/types.h>

/*
 * XOR-accumulate bytes (rounded down to 256) of buf into acc[32].
 * Uses AVX2: call only between kernel_fpu_begin() and kernel_fpu_end().
 */
void tb_avx2_xor_read(const void *buf, size_t bytes, u64 acc[32]);

#endif
