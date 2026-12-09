#ifndef GROUP_GE_H 
#define GROUP_GE_H

#include "fe25519.h"

#define GROUP_GE_PACKEDBYTES 32

typedef struct
{	
	fe25519 x;
	fe25519 y;
	fe25519 z;
	fe25519 t;
} group_ge;

/* Cached affine point used by fixed-base addition: y+x, y-x, 2*d*x*y. */
typedef struct
{
  fe25519 y_plus_x;
  fe25519 y_minus_x;
  fe25519 t2d;
} group_ge_cached;

extern const group_ge group_ge_base;
extern const group_ge group_ge_neutral;

int  group_ge_unpack(group_ge *r, const unsigned char x[GROUP_GE_PACKEDBYTES]);
void group_ge_pack(unsigned char r[GROUP_GE_PACKEDBYTES], const group_ge *x);

void group_ge_add(group_ge *r, const group_ge *x, const group_ge *y);
void group_ge_add_cached(group_ge *r, const group_ge *x, const group_ge_cached *y);
void group_ge_double(group_ge *r, const group_ge *x);
void group_ge_cswap(group_ge *x, group_ge *y, unsigned char b);

#endif
