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
  int16_t t;

  __asm__ (
    "smulbb %[t], %[a], %[qinv]\n\t"          /* t = (int16)a * QINV        */
    "smlabb %[t], %[t], %[nq],  %[a]\n\t"     /* t = (int16)t * (-q) + a    */
    "asr    %[t], %[t], #16"                  /* t >>= 16                   */
    : [t]    "=&r" (t)
    : [a]    "r"   (a),
      [qinv] "r"   (QINV),
      [nq]   "r"   (-KYBER_Q)
  );
  return t;
}

#define barrett_reduce KYBER_NAMESPACE(barrett_reduce)
int16_t barrett_reduce(int16_t a);

static inline int16_t barrett_reduce_inline(int16_t a)
{


  int32_t t, r = a;
  const int32_t c = (((1<<26) + KYBER_Q/2)/KYBER_Q) << 6;
  __asm__ (
        "smmulr %0, %1, %2 \n\t"
        "mls    %1, %0, %3, %1"
        : "=&r" (t), "+r" (r)
        : "r" (c), "r" (KYBER_Q)
    );
  return (int16_t)r;
}

#endif
