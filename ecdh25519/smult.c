#include "group.h"
#include "smult.h"

/* Affine (Z=1) multiples of the fixed base point, generated offline.
 * T is X*Y for the extended-coordinate addition formulas. */
static const group_ge base_table[16] = {
  { {{UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0)}}, {{UINT64_C(0x1), UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0)}} }, /* 0*B */
  { {{UINT64_C(0x62d608f25d51a), UINT64_C(0x412a4b4f6592a), UINT64_C(0x75b7171a4b31d), UINT64_C(0x1ff60527118fe), UINT64_C(0x216936d3cd6e5)}}, {{UINT64_C(0x6666666666658), UINT64_C(0x4cccccccccccc), UINT64_C(0x1999999999999), UINT64_C(0x3333333333333), UINT64_C(0x6666666666666)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x68ab3a5b7dda3), UINT64_C(0xeea2a5eadbb), UINT64_C(0x2af8df483c27e), UINT64_C(0x332b375274732), UINT64_C(0x67875f0fd78b7)}} }, /* 1*B */
  { {{UINT64_C(0x5a14e2843ce0e), UINT64_C(0xa2baf48bf078), UINT64_C(0xcf9eb0203639), UINT64_C(0x2361e821dbe8c), UINT64_C(0x36ab384c9f5a0)}}, {{UINT64_C(0x746ae6af8a3c9), UINT64_C(0x22c870a2ac1cb), UINT64_C(0x6887d5a5ce43d), UINT64_C(0x4e10ed12f7464), UINT64_C(0x2260cdf309232)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x23f556d69b401), UINT64_C(0x1383ee48056e3), UINT64_C(0x40ed04d75e6b3), UINT64_C(0x46e0ef2af8439), UINT64_C(0x2498a7850b2f6)}} }, /* 2*B */
  { {{UINT64_C(0x2485fd3f8e25c), UINT64_C(0x3302c4910d58c), UINT64_C(0x36b20e98d0e60), UINT64_C(0x7a48ffa573a1f), UINT64_C(0x67ae9c4a22928)}}, {{UINT64_C(0x3684878f5b4d4), UINT64_C(0x2ece480608058), UINT64_C(0x9a7bde7c5bb0), UINT64_C(0x4d5d09350c730), UINT64_C(0x1267b1d177ee6)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x108fa78b3a41a), UINT64_C(0x17f62df8959bf), UINT64_C(0x6e4549d709cd6), UINT64_C(0x28875f79bc1d6), UINT64_C(0x2a4d025cb1dd9)}} }, /* 3*B */
  { {{UINT64_C(0x2a657c4c9f870), UINT64_C(0x3279c2a8e927), UINT64_C(0xd483e469ce7b), UINT64_C(0xa34192ea5c3d), UINT64_C(0x203da8db56cff)}}, {{UINT64_C(0xab61ca32112f), UINT64_C(0x65d45e1fe1be7), UINT64_C(0x355c5b133c8a0), UINT64_C(0x2f0a3875c42c0), UINT64_C(0x47d0e827cb159)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x722f6728a1358), UINT64_C(0x3d6dba0f94bf1), UINT64_C(0x1f0a581c6578c), UINT64_C(0x306390a5d3563), UINT64_C(0x22783cd8d8732)}} }, /* 4*B */
  { {{UINT64_C(0x9cc0322ef233), UINT64_C(0x727c37c34b228), UINT64_C(0x4b6977970a067), UINT64_C(0x43dfe77be7be8), UINT64_C(0x49fda73eade35)}}, {{UINT64_C(0x21f83d676c8ed), UINT64_C(0x15128616ba21a), UINT64_C(0x6491998c4a0bb), UINT64_C(0x737f016370a44), UINT64_C(0x5f4825b298fea)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x150bcf3e801d0), UINT64_C(0xa00124d7ec83), UINT64_C(0x4db1fe6bee53a), UINT64_C(0x6a618b0752843), UINT64_C(0x745c562c9c593)}} }, /* 5*B */
  { {{UINT64_C(0x2741a7dcbf23d), UINT64_C(0x4d8f6884ef07), UINT64_C(0x428a6fa879666), UINT64_C(0xe315756606e), UINT64_C(0x4c9797ba7a456)}}, {{UINT64_C(0x27ad0f9497ef4), UINT64_C(0xd289ad6c183a), UINT64_C(0x53df5dfe505f0), UINT64_C(0x4508edb84d3fe), UINT64_C(0x54de3fc2886d)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x6d6c8b44ef1d2), UINT64_C(0x28f8fb91378f9), UINT64_C(0x79f73102ebe48), UINT64_C(0x27c142ad4ca7), UINT64_C(0x3c32efd109aa6)}} }, /* 6*B */
  { {{UINT64_C(0x5981af50e4107), UINT64_C(0x6777e39d2ab0a), UINT64_C(0x476041e0fa027), UINT64_C(0x6a774f1f70ca5), UINT64_C(0x14568685fcf4b)}}, {{UINT64_C(0x4c4b59f4062b8), UINT64_C(0xdef57e47a258), UINT64_C(0x4dab507c220ad), UINT64_C(0x297c3e732346e), UINT64_C(0x31c563e32b47d)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x545565587ed1b), UINT64_C(0x543d3549c8217), UINT64_C(0x756ead14a518c), UINT64_C(0x70dcdf416e2c4), UINT64_C(0x119e77b11d165)}} }, /* 7*B */
  { {{UINT64_C(0x7fdbc08a584c8), UINT64_C(0x7700d31732770), UINT64_C(0x13b3e4faceb19), UINT64_C(0xdb214316ae7c), UINT64_C(0x6742e15f97d77)}}, {{UINT64_C(0x75ba9fc37b9b4), UINT64_C(0x78c43dc9263c5), UINT64_C(0x22bce3e05e0f3), UINT64_C(0x1bcb756b784b3), UINT64_C(0x21d30600c9e57)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x6f41ad41a51bf), UINT64_C(0x5a689857eadf7), UINT64_C(0x2cf664d17c339), UINT64_C(0x5708b04614d9c), UINT64_C(0x2c4f59ecedf7e)}} }, /* 8*B */
  { {{UINT64_C(0x23065185715c), UINT64_C(0x385c9c0529a7c), UINT64_C(0x6508ae21b6039), UINT64_C(0xb28df99b7037), UINT64_C(0x357cc970c8007)}}, {{UINT64_C(0x644845522f1c0), UINT64_C(0x2646dc88618e9), UINT64_C(0x3cb4bf47de240), UINT64_C(0x6fa595f7e74ab), UINT64_C(0x7f3d23c2c2dd0)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x3386f88b2f465), UINT64_C(0x41eee064fcb87), UINT64_C(0x51f35d05ecf52), UINT64_C(0x5fcedb33b56fb), UINT64_C(0x5c70fc48ea87c)}} }, /* 9*B */
  { {{UINT64_C(0x51f224877f94f), UINT64_C(0x1db06df028892), UINT64_C(0x2f219dc81fa39), UINT64_C(0x6baa2385b0769), UINT64_C(0x602c797e30ca6)}}, {{UINT64_C(0x74b06ae87b2c), UINT64_C(0xa7bc1d087751), UINT64_C(0x262ff3c95da9a), UINT64_C(0x23be47226aa64), UINT64_C(0x637ffcaa7a1b2)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x74c95035bc63e), UINT64_C(0x6967724a4a87c), UINT64_C(0x6d15dfdd3d6a7), UINT64_C(0x149445fe88184), UINT64_C(0x36e05f3266735)}} }, /* 10*B */
  { {{UINT64_C(0x7d2c1207cf3cb), UINT64_C(0x658b27aaa5fe5), UINT64_C(0x1c490e34e0696), UINT64_C(0x20bdb6783c6eb), UINT64_C(0x14e528b1154be)}}, {{UINT64_C(0x72dc36a033713), UINT64_C(0x387938b1a8611), UINT64_C(0x3fc3f38496164), UINT64_C(0x5cbad37be71a0), UINT64_C(0x2d9082313f21a)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x5cf2edb5beed4), UINT64_C(0x3bc31f906fd70), UINT64_C(0x5ab6fd640007), UINT64_C(0x4511ce5535f79), UINT64_C(0x5ae6a565800f2)}} }, /* 11*B */
  { {{UINT64_C(0x2fe6678f0902d), UINT64_C(0x470b8276855cc), UINT64_C(0x289276cca56fc), UINT64_C(0x69aaf67b87006), UINT64_C(0x4719e17e016e5)}}, {{UINT64_C(0x281dc2e2de4f9), UINT64_C(0x68a4e72cce67a), UINT64_C(0x5e096e15921fa), UINT64_C(0x11738eb62731), UINT64_C(0x4070ce608bce8)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x4c3128e4b1ccb), UINT64_C(0x918b62757abd), UINT64_C(0x73401bc3c7bc3), UINT64_C(0x4509033e9d418), UINT64_C(0x2b344e203a485)}} }, /* 12*B */
  { {{UINT64_C(0xe073b7c05fed), UINT64_C(0x511a456f706f0), UINT64_C(0xb4c13e210f8f), UINT64_C(0x3666d99d6f814), UINT64_C(0x107427e0d5f36)}}, {{UINT64_C(0x7e1aeea401f80), UINT64_C(0x6451344e470fd), UINT64_C(0x36a26e0dd033e), UINT64_C(0x5ba3c23301169), UINT64_C(0x12dbb00ded538)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x4dccde8de2f53), UINT64_C(0x23d65d1df8a45), UINT64_C(0x5588ce16c52a9), UINT64_C(0x23062e06eb0e6), UINT64_C(0x412806b917be6)}} }, /* 13*B */
  { {{UINT64_C(0x67353b58515b9), UINT64_C(0x307c730655471), UINT64_C(0x32aec57637b9b), UINT64_C(0x55782463d44ae), UINT64_C(0x205f3b42f5884)}}, {{UINT64_C(0x1fd98899c2839), UINT64_C(0x50336c4cb906d), UINT64_C(0x6dc0afe9d2263), UINT64_C(0x5c08add68bd65), UINT64_C(0x4e50256f50c4c)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x33d2ca271c2e0), UINT64_C(0x7fccc88bc1122), UINT64_C(0x2ff91e5c79d0d), UINT64_C(0x707c753055f9e), UINT64_C(0x66432d1463a87)}} }, /* 14*B */
  { {{UINT64_C(0x17f3e66a18dc1), UINT64_C(0x68ee03139720c), UINT64_C(0x481067b658c4d), UINT64_C(0x21aee2d637cae), UINT64_C(0x4f162deaec2ec)}}, {{UINT64_C(0x54cc4ad2e5cdf), UINT64_C(0x314335354328d), UINT64_C(0x34a4cc6b396bc), UINT64_C(0x17aa8b17b80b2), UINT64_C(0x12cbfb2d04ff2)}}, {{1, 0, 0, 0, 0}}, {{UINT64_C(0x57f335c92bf29), UINT64_C(0x1fc815cbea281), UINT64_C(0x5d8378be98eda), UINT64_C(0x248d5927e9120), UINT64_C(0x5e33f00e36b77)}} } /* 15*B */
};


int crypto_scalarmult(unsigned char *ss, const unsigned char *sk, const unsigned char *pk)
{
  group_ge p, r0, r1, sum, doubled;
  unsigned char t[32];
  unsigned char swap = 0;
  int i;

  for(i=0;i<32;i++) {
    t[i] = sk[i];
  }

  t[0] &= 248;
  t[31] &= 127;
  t[31] |= 64;

  if(group_ge_unpack(&p, pk)) return -1;

  /* Edwards-coordinate ladder: fixed work and no scalar-dependent branch.
   * Carry the previous bit so each round needs one swap, not two. */
  r0 = group_ge_neutral;
  r1 = p;
  for(i=255;i>=0;i--)
  {
    unsigned char bit = (unsigned char)((t[i >> 3] >> (i & 7)) & 1);
    swap ^= bit;
    group_ge_cswap(&r0, &r1, swap);
    swap = bit;
    group_ge_add(&sum, &r0, &r1);
    group_ge_double(&doubled, &r0);
    r1 = sum;
    r0 = doubled;
  }
  group_ge_cswap(&r0, &r1, swap);

  group_ge_pack(ss, &r0);
  return 0;
}

int crypto_scalarmult_base(unsigned char *pk, const unsigned char *sk)
{
  group_ge acc, selected;
  unsigned char t[32];
  int i, j;

  for(i = 0; i < 32; i++) t[i] = sk[i];
  t[0] &= 248;
  t[31] &= 127;
  t[31] |= 64;

  /* Process four bits at a time, scanning every precomputed entry so
   * selection remains constant-time with respect to the secret scalar. */
  acc = group_ge_neutral;
  for(i = 63; i >= 0; i--)
  {
    unsigned char digit = (unsigned char)((t[(i * 4) >> 3] >> ((i * 4) & 7)) & 15);
    selected = group_ge_neutral;
    for(j = 0; j < 16; j++) {
      unsigned char match = (unsigned char)(digit == (unsigned char)j);
      fe25519_cmov(&selected.x, &base_table[j].x, match);
      fe25519_cmov(&selected.y, &base_table[j].y, match);
      fe25519_cmov(&selected.t, &base_table[j].t, match);
    }
    if(i != 63) {
      group_ge_double(&acc, &acc);
      group_ge_double(&acc, &acc);
      group_ge_double(&acc, &acc);
      group_ge_double(&acc, &acc);
    }
    group_ge_add(&acc, &acc, &selected);
  }
  group_ge_pack(pk, &acc);
  return 0;
}


