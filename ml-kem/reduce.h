#ifndef REDUCE_H
#define REDUCE_H

#include <stdint.h>
#include "params.h"

#define MONT -1044 // 2^16 mod q
#define QINV -3327 // q^-1 mod 2^16

#define montgomery_reduce KYBER_NAMESPACE(montgomery_reduce)
int16_t montgomery_reduce(int32_t a);

/* Inline form for the NTT and polynomial loops that call this per coefficient. */
static inline int16_t montgomery_reduce_inline(int32_t a)
{
  int16_t t = (int16_t)a*QINV;
  t = (a - (int32_t)t*KYBER_Q) >> 16;
  return t;
}

#define barrett_reduce KYBER_NAMESPACE(barrett_reduce)
int16_t barrett_reduce(int16_t a);

static inline int16_t barrett_reduce_inline(int16_t a)
{
  const int16_t v = ((1<<26) + KYBER_Q/2)/KYBER_Q;
  int16_t t = ((int32_t)v*a + (1<<25)) >> 26;
  t *= KYBER_Q;
  return a - t;
}

#endif
