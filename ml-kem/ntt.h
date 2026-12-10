#ifndef NTT_H
#define NTT_H

#include <stdint.h>
#include "params.h"
#include "reduce.h"

static inline int16_t fqmul_inline(int16_t a, int16_t b)
{
  return montgomery_reduce_inline((int32_t)a*b);
}

static inline void basemul_inline(int16_t r[2],
                                  const int16_t a[2],
                                  const int16_t b[2],
                                  int16_t zeta)
{
  r[0] = fqmul_inline(a[1], b[1]);
  r[0] = fqmul_inline(r[0], zeta);
  r[0] += fqmul_inline(a[0], b[0]);
  r[1] = fqmul_inline(a[0], b[1]);
  r[1] += fqmul_inline(a[1], b[0]);
}

#define zetas KYBER_NAMESPACE(zetas)
extern const int16_t zetas[128];

#define ntt KYBER_NAMESPACE(ntt)
void ntt(int16_t poly[256]);

#define invntt KYBER_NAMESPACE(invntt)
void invntt(int16_t poly[256]);

#define basemul KYBER_NAMESPACE(basemul)
void basemul(int16_t r[2], const int16_t a[2], const int16_t b[2], int16_t zeta);

#endif
