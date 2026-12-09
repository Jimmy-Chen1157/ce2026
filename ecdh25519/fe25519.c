#include <stdio.h>
#include "fe25519.h"

/* p = 2^255 - 19, represented in radix 2^51. */
#define FE_MASK ((UINT64_C(1) << 51) - 1)

const fe25519 fe25519_zero = {{0, 0, 0, 0, 0}};
const fe25519 fe25519_one = {{1, 0, 0, 0, 0}};
const fe25519 fe25519_two = {{2, 0, 0, 0, 0}};
const fe25519 fe25519_sqrtm1 = {{0x61b274a0ea0b0, 0xd5a5fc8f189d, 0x7ef5e9cbd0c60, 0x78595a6804c9e, 0x2b8324804fc1d}};
const fe25519 fe25519_msqrtm1 = {{0x1e4d8b5f15f3d, 0x72a5a0370e762, 0x10a16342f39f, 0x7a6a597fb361, 0x547cdb7fb03e2}};
const fe25519 fe25519_m1 = {{0x7ffffffffffec, 0x7ffffffffffff, 0x7ffffffffffff, 0x7ffffffffffff, 0x7ffffffffffff}};

/* Shared with the Cortex-M4 add routine after its word-level limb sums. */
void fe25519_carry(fe25519 *r)
{
  unsigned i, round;
  /* A top-limb fold can create a carry in limb 0, so normalize again. */
  for (round = 0; round < 3; ++round) {
    uint64_t c;
    for (i = 0; i < 4; ++i) {
      c = r->v[i] >> 51;
      r->v[i] &= FE_MASK;
      r->v[i + 1] += c;
    }
    c = r->v[4] >> 51;
    r->v[4] &= FE_MASK;
    r->v[0] += c * 19;
  }
}

void fe25519_freeze(fe25519 *r)
{
  uint64_t q, mask;
  unsigned i;
  fe25519_carry(r);
  /* q is one exactly when the normalized value is at least p. */
  q = (r->v[0] + 19) >> 51;
  for (i = 1; i < 4; ++i)
    q = (r->v[i] + q) >> 51;
  q = (r->v[4] + q) >> 51;
  mask = UINT64_C(0) - q;
  for (i = 0; i < 5; ++i) {
    uint64_t sub = (i==0) ? (FE_MASK-18) : FE_MASK;
    r->v[i] -= mask & sub;
  }
}

void fe25519_unpack(fe25519 *r, const unsigned char x[32])
{
  uint64_t x0 = 0, x1 = 0, x2 = 0, x3 = 0, x4 = 0;
  unsigned i;
  for (i = 0; i < 7; ++i) {
    x0 |= (uint64_t)x[i] << (8 * i);
    x1 |= (uint64_t)x[i + 6] << (8 * i);
    x4 |= (uint64_t)x[i + 25] << (8 * i);
  }
  for (i = 0; i < 8; ++i) {
    x2 |= (uint64_t)x[i + 12] << (8 * i);
    x3 |= (uint64_t)x[i + 19] << (8 * i);
  }
  r->v[0] = x0 & FE_MASK;
  r->v[1] = (x1 >> 3) & FE_MASK;
  r->v[2] = (x2 >> 6) & FE_MASK;
  r->v[3] = (x3 >> 1) & FE_MASK;
  r->v[4] = (x4 >> 4) & FE_MASK;
}

void fe25519_pack(unsigned char r[32], const fe25519 *x)
{
  fe25519 y = *x;
  unsigned i;
  fe25519_freeze(&y);
  for (i = 0; i < 32; ++i) {
    unsigned bit = 8 * i;
    unsigned limb = bit / 51;
    unsigned shift = bit % 51;
    uint64_t value = y.v[limb] >> shift;
    if (shift > 43 && limb < 4)
      value |= y.v[limb + 1] << (51 - shift);
    r[i] = (unsigned char)value;
  }
}

int fe25519_iseq(const fe25519 *x, const fe25519 *y)
{
  fe25519 a = *x, b = *y;
  unsigned i;
  uint64_t d = 0;
  fe25519_freeze(&a);
  fe25519_freeze(&b);
  for (i = 0; i < 5; ++i)
    d |= a.v[i] ^ b.v[i];
  /* Convert zero/nonzero to 1/0 without a data-dependent branch. */
  return (int)(((d | (UINT64_C(0) - d)) >> 63) ^ 1U);
}
int fe25519_iseq_vartime(const fe25519 *x, const fe25519 *y)
{
  return fe25519_iseq(x, y);
}

int fe25519_iszero(const fe25519 *x)
{
  return fe25519_iseq(x, &fe25519_zero);
}

int fe25519_isone(const fe25519 *x)
{
  return fe25519_iseq(x, &fe25519_one);
}

int fe25519_isnegative(const fe25519 *x)
{
  fe25519 t = *x;
  fe25519_freeze(&t);
  return (int)(t.v[0] & 1);
}

unsigned char fe25519_getparity(const fe25519 *x)
{
  return (unsigned char)fe25519_isnegative(x);
}

void fe25519_setone(fe25519 *r)
{
  *r = fe25519_one;
}

void fe25519_setzero(fe25519 *r)
{
  *r = fe25519_zero;
}

void fe25519_double(fe25519 *r, const fe25519 *x)
{
  fe25519_add(r, x, x);
}

void fe25519_triple(fe25519 *r, const fe25519 *x)
{
  fe25519_double(r, x);
  fe25519_add(r, r, x);
}

void fe25519_sub(fe25519 *r, const fe25519 *x, const fe25519 *y)
{
  unsigned i;
  r->v[0] = x->v[0] + 2 * (FE_MASK - 18) - y->v[0];
  for (i = 1; i < 5; ++i)
    r->v[i] = x->v[i] + 2 * FE_MASK - y->v[i];
  fe25519_carry(r);
}

void fe25519_neg(fe25519 *r, const fe25519 *x)
{
  fe25519_sub(r, &fe25519_zero, x);
}

/* Ordered 32x32 -> 64-bit accumulation maps to UMLAL on Cortex-M4.
 * Pairing independent accumulators lets operand loads overlap an earlier
 * multiply, reducing Cortex-M4 load-use and accumulator dependency stalls.
 * The largest scaled chunk is 38 * (2^26 - 1), which fits in uint32_t.
 */
#if defined(__ARM_ARCH_7EM__)
#define FE_MULADD(acc, a, b) do { \
  uint32_t fe_ma_a = (uint32_t)(a); \
  uint32_t fe_ma_b = (uint32_t)(b); \
  __asm__("umlal %Q0, %R0, %1, %2" \
          : "+r"(acc) : "r"(fe_ma_a), "r"(fe_ma_b)); \
} while (0)
#define FE_MULADD2(acc0, a0, b0, acc1, a1, b1) do { \
  uint32_t fe_ma_a0 = (uint32_t)(a0); \
  uint32_t fe_ma_b0 = (uint32_t)(b0); \
  uint32_t fe_ma_a1 = (uint32_t)(a1); \
  uint32_t fe_ma_b1 = (uint32_t)(b1); \
  __asm__("umlal %Q0, %R0, %2, %3\n\t" \
          "umlal %Q1, %R1, %4, %5" \
          : "+&r"(acc0), "+&r"(acc1) \
          : "r"(fe_ma_a0), "r"(fe_ma_b0), \
            "r"(fe_ma_a1), "r"(fe_ma_b1)); \
} while (0)
#else
#define FE_MULADD(acc, a, b) \
  ((acc) += (uint64_t)(uint32_t)(a) * (uint32_t)(b))
#define FE_MULADD2(acc0, a0, b0, acc1, a1, b1) do { \
  FE_MULADD(acc0, a0, b0); \
  FE_MULADD(acc1, a1, b1); \
} while (0)
#endif

void fe25519_mul(fe25519 *r, const fe25519 *x, const fe25519 *y)
{
  /*
   * Cortex-M4 compilers do not provide a native 128-bit integer type. Split
   * the radix-2^51 limbs into alternating 26- and 25-bit limbs so every
   * product and convolution sum fits in uint64_t.
   */
  uint32_t a[10], b[10];
  uint64_t h[10];
  unsigned i;
  for (i = 0; i < 5; ++i) {
    a[2 * i] = x->v[i] & ((UINT64_C(1) << 26) - 1);
    a[2 * i + 1] = x->v[i] >> 26;
    b[2 * i] = y->v[i] & ((UINT64_C(1) << 26) - 1);
    b[2 * i + 1] = y->v[i] >> 26;
  }
  /*
   * Fixed convolution in alternating 26/25-bit radix. Odd/odd pairs need
   * an extra factor of two; terms beyond bit 254 fold by 2^255 == 19 mod p.
   */
  uint64_t h0 = 0, h1 = 0;
  FE_MULADD2(h0, a[0], b[0], h1, a[0], b[1]);
  FE_MULADD2(h0, a[1] * 38U, b[9], h1, a[1], b[0]);
  FE_MULADD2(h0, a[2] * 19U, b[8], h1, a[2] * 19U, b[9]);
  FE_MULADD2(h0, a[3] * 38U, b[7], h1, a[3] * 19U, b[8]);
  FE_MULADD2(h0, a[4] * 19U, b[6], h1, a[4] * 19U, b[7]);
  FE_MULADD2(h0, a[5] * 38U, b[5], h1, a[5] * 19U, b[6]);
  FE_MULADD2(h0, a[6] * 19U, b[4], h1, a[6] * 19U, b[5]);
  FE_MULADD2(h0, a[7] * 38U, b[3], h1, a[7] * 19U, b[4]);
  FE_MULADD2(h0, a[8] * 19U, b[2], h1, a[8] * 19U, b[3]);
  FE_MULADD2(h0, a[9] * 38U, b[1], h1, a[9] * 19U, b[2]);
  h[0] = h0;
  h[1] = h1;
  uint64_t h2 = 0, h3 = 0;
  FE_MULADD2(h2, a[0], b[2], h3, a[0], b[3]);
  FE_MULADD2(h2, a[1] * 2U, b[1], h3, a[1], b[2]);
  FE_MULADD2(h2, a[2], b[0], h3, a[2], b[1]);
  FE_MULADD2(h2, a[3] * 38U, b[9], h3, a[3], b[0]);
  FE_MULADD2(h2, a[4] * 19U, b[8], h3, a[4] * 19U, b[9]);
  FE_MULADD2(h2, a[5] * 38U, b[7], h3, a[5] * 19U, b[8]);
  FE_MULADD2(h2, a[6] * 19U, b[6], h3, a[6] * 19U, b[7]);
  FE_MULADD2(h2, a[7] * 38U, b[5], h3, a[7] * 19U, b[6]);
  FE_MULADD2(h2, a[8] * 19U, b[4], h3, a[8] * 19U, b[5]);
  FE_MULADD2(h2, a[9] * 38U, b[3], h3, a[9] * 19U, b[4]);
  h[2] = h2;
  h[3] = h3;
  uint64_t h4 = 0, h5 = 0;
  FE_MULADD2(h4, a[0], b[4], h5, a[0], b[5]);
  FE_MULADD2(h4, a[1] * 2U, b[3], h5, a[1], b[4]);
  FE_MULADD2(h4, a[2], b[2], h5, a[2], b[3]);
  FE_MULADD2(h4, a[3] * 2U, b[1], h5, a[3], b[2]);
  FE_MULADD2(h4, a[4], b[0], h5, a[4], b[1]);
  FE_MULADD2(h4, a[5] * 38U, b[9], h5, a[5], b[0]);
  FE_MULADD2(h4, a[6] * 19U, b[8], h5, a[6] * 19U, b[9]);
  FE_MULADD2(h4, a[7] * 38U, b[7], h5, a[7] * 19U, b[8]);
  FE_MULADD2(h4, a[8] * 19U, b[6], h5, a[8] * 19U, b[7]);
  FE_MULADD2(h4, a[9] * 38U, b[5], h5, a[9] * 19U, b[6]);
  h[4] = h4;
  h[5] = h5;
  uint64_t h6 = 0, h7 = 0;
  FE_MULADD2(h6, a[0], b[6], h7, a[0], b[7]);
  FE_MULADD2(h6, a[1] * 2U, b[5], h7, a[1], b[6]);
  FE_MULADD2(h6, a[2], b[4], h7, a[2], b[5]);
  FE_MULADD2(h6, a[3] * 2U, b[3], h7, a[3], b[4]);
  FE_MULADD2(h6, a[4], b[2], h7, a[4], b[3]);
  FE_MULADD2(h6, a[5] * 2U, b[1], h7, a[5], b[2]);
  FE_MULADD2(h6, a[6], b[0], h7, a[6], b[1]);
  FE_MULADD2(h6, a[7] * 38U, b[9], h7, a[7], b[0]);
  FE_MULADD2(h6, a[8] * 19U, b[8], h7, a[8] * 19U, b[9]);
  FE_MULADD2(h6, a[9] * 38U, b[7], h7, a[9] * 19U, b[8]);
  h[6] = h6;
  h[7] = h7;
  uint64_t h8 = 0, h9 = 0;
  FE_MULADD2(h8, a[0], b[8], h9, a[0], b[9]);
  FE_MULADD2(h8, a[1] * 2U, b[7], h9, a[1], b[8]);
  FE_MULADD2(h8, a[2], b[6], h9, a[2], b[7]);
  FE_MULADD2(h8, a[3] * 2U, b[5], h9, a[3], b[6]);
  FE_MULADD2(h8, a[4], b[4], h9, a[4], b[5]);
  FE_MULADD2(h8, a[5] * 2U, b[3], h9, a[5], b[4]);
  FE_MULADD2(h8, a[6], b[2], h9, a[6], b[3]);
  FE_MULADD2(h8, a[7] * 2U, b[1], h9, a[7], b[2]);
  FE_MULADD2(h8, a[8], b[0], h9, a[8], b[1]);
  FE_MULADD2(h8, a[9] * 38U, b[9], h9, a[9], b[0]);
  h[8] = h8;
  h[9] = h9;

  /* Carry in radix 2^26, 2^25, ...; 2^255 folds back as 19. */
  for (unsigned round = 0; round < 3; ++round) {
    for (i = 0; i < 9; ++i) {
      unsigned bits = (i & 1) ? UINT32_C(25) : UINT64_C(26);
      uint64_t c = h[i] >> bits;
    h[i] &= (UINT64_C(1) << bits) - 1;
    h[i + 1] += c;
    }
  h[0] += (h[9] >> 25) * 19;
  h[9] &= (UINT64_C(1) << 25) - 1;
  }
  r->v[0] = h[0] | (h[1] << 26);
  r->v[1] = h[2] | (h[3] << 26);
  r->v[2] = h[4] | (h[5] << 26);
  r->v[3] = h[6] | (h[7] << 26);
  r->v[4] = h[8] | (h[9] << 26);
}
void fe25519_square(fe25519 *r, const fe25519 *x)
{
  uint32_t a[10];
  uint64_t h[10];
  unsigned i;
  for (i = 0; i < 5; ++i) {
    a[2 * i] = x->v[i] & ((UINT64_C(1) << 26) - 1);
    a[2 * i + 1] = x->v[i] >> 26;
  }
  /* Symmetric fixed convolution: each off-diagonal product is doubled. */
  uint64_t h0 = 0, h1 = 0;
  FE_MULADD2(h0, a[0], a[0], h1, a[0] * 2U, a[1]);
  FE_MULADD2(h0, a[1] * 38U, a[9], h1, a[2] * 38U, a[9]);
  FE_MULADD2(h0, a[1] * 38U, a[9], h1, a[3] * 38U, a[8]);
  FE_MULADD2(h0, a[2] * 38U, a[8], h1, a[4] * 38U, a[7]);
  FE_MULADD2(h0, a[3] * 38U, a[7], h1, a[5] * 38U, a[6]);
  FE_MULADD(h0, a[3] * 38U, a[7]);
  FE_MULADD(h0, a[4] * 38U, a[6]);
  FE_MULADD(h0, a[5] * 38U, a[5]);
  h[0] = h0;
  h[1] = h1;
  uint64_t h2 = 0, h3 = 0;
  FE_MULADD2(h2, a[0] * 2U, a[2], h3, a[0] * 2U, a[3]);
  FE_MULADD2(h2, a[1] * 2U, a[1], h3, a[1] * 2U, a[2]);
  FE_MULADD2(h2, a[3] * 38U, a[9], h3, a[4] * 38U, a[9]);
  FE_MULADD2(h2, a[3] * 38U, a[9], h3, a[5] * 38U, a[8]);
  FE_MULADD2(h2, a[4] * 38U, a[8], h3, a[6] * 38U, a[7]);
  FE_MULADD(h2, a[5] * 38U, a[7]);
  FE_MULADD(h2, a[5] * 38U, a[7]);
  FE_MULADD(h2, a[6] * 19U, a[6]);
  h[2] = h2;
  h[3] = h3;
  uint64_t h4 = 0, h5 = 0;
  FE_MULADD2(h4, a[0] * 2U, a[4], h5, a[0] * 2U, a[5]);
  FE_MULADD2(h4, a[1] * 4U, a[3], h5, a[1] * 2U, a[4]);
  FE_MULADD2(h4, a[2], a[2], h5, a[2] * 2U, a[3]);
  FE_MULADD2(h4, a[5] * 38U, a[9], h5, a[6] * 38U, a[9]);
  FE_MULADD2(h4, a[5] * 38U, a[9], h5, a[7] * 38U, a[8]);
  FE_MULADD(h4, a[6] * 38U, a[8]);
  FE_MULADD(h4, a[7] * 38U, a[7]);
  h[4] = h4;
  h[5] = h5;
  uint64_t h6 = 0, h7 = 0;
  FE_MULADD2(h6, a[0] * 2U, a[6], h7, a[0] * 2U, a[7]);
  FE_MULADD2(h6, a[1] * 4U, a[5], h7, a[1] * 2U, a[6]);
  FE_MULADD2(h6, a[2] * 2U, a[4], h7, a[2] * 2U, a[5]);
  FE_MULADD2(h6, a[3] * 2U, a[3], h7, a[3] * 2U, a[4]);
  FE_MULADD2(h6, a[7] * 38U, a[9], h7, a[8] * 38U, a[9]);
  FE_MULADD(h6, a[7] * 38U, a[9]);
  FE_MULADD(h6, a[8] * 19U, a[8]);
  h[6] = h6;
  h[7] = h7;
  uint64_t h8 = 0, h9 = 0;
  FE_MULADD2(h8, a[0] * 2U, a[8], h9, a[0] * 2U, a[9]);
  FE_MULADD2(h8, a[1] * 4U, a[7], h9, a[1] * 2U, a[8]);
  FE_MULADD2(h8, a[2] * 2U, a[6], h9, a[2] * 2U, a[7]);
  FE_MULADD2(h8, a[3] * 4U, a[5], h9, a[3] * 2U, a[6]);
  FE_MULADD2(h8, a[4], a[4], h9, a[4] * 2U, a[5]);
  FE_MULADD(h8, a[9] * 38U, a[9]);
  h[8] = h8;
  h[9] = h9;
  for (unsigned round = 0; round < 3; ++round) {
    for (i = 0; i < 9; ++i) {
      unsigned bits = (i & 1) ? 25 : 26;
      uint64_t c = h[i] >> bits;
    h[i] &= (UINT64_C(1) << bits) - 1;
    h[i + 1] += c;
    }
  h[0] += (h[9] >> 25) * 19;
  h[9] &= (UINT64_C(1) << 25) - 1;
  }
  r->v[0] = h[0] | (h[1] << 26);
  r->v[1] = h[2] | (h[3] << 26);
  r->v[2] = h[4] | (h[5] << 26);
  r->v[3] = h[6] | (h[7] << 26);
  r->v[4] = h[8] | (h[9] << 26);
}

void fe25519_pow2523(fe25519 *r, const fe25519 *x)
{
  fe25519 z2, z9, z11, z2_5_0, z2_10_0, z2_20_0, z2_50_0, z2_100_0, t;
  int i;

  fe25519_square(&z2, x);
  fe25519_square(&t, &z2);
  fe25519_square(&t, &t);
  fe25519_mul(&z9, &t, x);
  fe25519_mul(&z11, &z9, &z2);
  fe25519_square(&t, &z11);
  fe25519_mul(&z2_5_0, &t, &z9);
  fe25519_square(&t, &z2_5_0);
  for (i = 1; i < 5; ++i)
    fe25519_square(&t, &t);
  fe25519_mul(&z2_10_0, &t, &z2_5_0);
  fe25519_square(&t, &z2_10_0);
  for (i = 1; i < 10; ++i)
    fe25519_square(&t, &t);
  fe25519_mul(&z2_20_0, &t, &z2_10_0);
  fe25519_square(&t, &z2_20_0);
  for (i = 1; i < 20; ++i)
    fe25519_square(&t, &t);
  fe25519_mul(&t, &t, &z2_20_0);
  fe25519_square(&t, &t);
  for (i = 1; i < 10; ++i)
    fe25519_square(&t, &t);
  fe25519_mul(&z2_50_0, &t, &z2_10_0);
  fe25519_square(&t, &z2_50_0);
  for (i = 1; i < 50; ++i)
    fe25519_square(&t, &t);
  fe25519_mul(&z2_100_0, &t, &z2_50_0);
  fe25519_square(&t, &z2_100_0);
  for (i = 1; i < 100; ++i)
    fe25519_square(&t, &t);
  fe25519_mul(&t, &t, &z2_100_0);
  fe25519_square(&t, &t);
  for (i = 1; i < 50; ++i)
    fe25519_square(&t, &t);
  fe25519_mul(&t, &t, &z2_50_0);
  fe25519_square(&t, &t);
  fe25519_square(&t, &t);
  fe25519_mul(r, &t, x);
}

void fe25519_invert(fe25519 *r, const fe25519 *x)
{
  fe25519 t, x2, x3;
  fe25519_pow2523(&t, x);
  fe25519_square(&t, &t);
  fe25519_square(&t, &t);
  fe25519_square(&t, &t);
  fe25519_square(&x2, x);
  fe25519_mul(&x3, &x2, x);
  fe25519_mul(r, &t, &x3);
}

void fe25519_invsqrt(fe25519 *r, const fe25519 *x)
{
  fe25519 den2, den3, den4, den6, chk, t, t2;
  int b;
  fe25519_square(&den2, x);
  fe25519_mul(&den3, &den2, x);
  fe25519_square(&den4, &den2);
  fe25519_mul(&den6, &den2, &den4);
  fe25519_mul(&t, &den6, x);
  fe25519_pow2523(&t, &t);
  fe25519_mul(&t, &t, &den3);
  fe25519_square(&chk, &t);
  fe25519_mul(&chk, &chk, x);
  fe25519_mul(&t2, &t, &fe25519_sqrtm1);
  b = 1 - fe25519_isone(&chk);
  fe25519_cmov(&t, &t2, (unsigned char)b);
  *r = t;
}

void fe25519_print(const fe25519 *x)
{
  unsigned char b[32];
  int i;
  fe25519_pack(b, x);
  for (i = 0; i < 32; ++i)
    printf("%02x", b[i]);
}
