#include "group.h"
#include "smult.h"

static unsigned char ct_equal_u8(unsigned char a, unsigned char b)
{
  uint32_t d = (uint32_t)(a ^ b);
  d |= 0U - d;
  return (unsigned char)((d >> 31) ^ 1U);
}

/* Cached affine multiples of the fixed base point, generated offline.
 * Each entry stores Y+X, Y-X and 2*d*X*Y for mixed-coordinate addition. */
static const group_ge_cached base_table[16] = {
  { {{UINT64_C(0x1), UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0)}}, {{UINT64_C(0x1), UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0)}}, {{UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0), UINT64_C(0x0)}} }, /* 0*B */
  { {{UINT64_C(0x493c6f58c3b85), UINT64_C(0xdf7181c325f7), UINT64_C(0xf50b0b3e4cb7), UINT64_C(0x5329385a44c32), UINT64_C(0x7cf9d3a33d4b)}}, {{UINT64_C(0x3905d740913e), UINT64_C(0xba2817d673a2), UINT64_C(0x23e2827f4e67c), UINT64_C(0x133d2e0c21a34), UINT64_C(0x44fd2f9298f81)}}, {{UINT64_C(0x11205877aaa68), UINT64_C(0x479955893d579), UINT64_C(0x50d66309b67a0), UINT64_C(0x2d42d0dbee5ee), UINT64_C(0x6f117b689f0c6)}} }, /* 1*B */
  { {{UINT64_C(0x4e7fc933c71d7), UINT64_C(0x2cf41feb6b244), UINT64_C(0x7581c0a7d1a76), UINT64_C(0x7172d534d32f0), UINT64_C(0x590c063fa87d2)}}, {{UINT64_C(0x1a56042b4d5a8), UINT64_C(0x189cc159ed153), UINT64_C(0x5b8deaa3cae04), UINT64_C(0x2aaf04f11b5d8), UINT64_C(0x6bb595a669c92)}}, {{UINT64_C(0x2a8b3a59b7a5f), UINT64_C(0x3abb359ef087f), UINT64_C(0x4f5a8c4db05af), UINT64_C(0x5b9a807d04205), UINT64_C(0x701af5b13ea50)}} }, /* 2*B */
  { {{UINT64_C(0x5b0a84cee9730), UINT64_C(0x61d10c97155e4), UINT64_C(0x4059cc8096a10), UINT64_C(0x47a608da8014f), UINT64_C(0x7a164e1b9a80f)}}, {{UINT64_C(0x11fe8a4fcd265), UINT64_C(0x7bcb8374faacc), UINT64_C(0x52f5af4ef4d4f), UINT64_C(0x5314098f98d10), UINT64_C(0x2ab91587555bd)}}, {{UINT64_C(0x6933f0dd0d889), UINT64_C(0x44386bb4c4295), UINT64_C(0x3cb6d3162508c), UINT64_C(0x26368b872a2c6), UINT64_C(0x5a2826af12b9b)}} }, /* 3*B */
  { {{UINT64_C(0x351b98efc099f), UINT64_C(0x68fbfa4a7050e), UINT64_C(0x42a49959d971b), UINT64_C(0x393e51a469efd), UINT64_C(0x680e910321e58)}}, {{UINT64_C(0x6050a056818bf), UINT64_C(0x62acc1f5532bf), UINT64_C(0x28141ccc9fa25), UINT64_C(0x24d61f471e683), UINT64_C(0x27933f4c7445a)}}, {{UINT64_C(0x3fbe9c476ff09), UINT64_C(0xaf6b982e4b42), UINT64_C(0xad1251ba78e5), UINT64_C(0x715aeedee7c88), UINT64_C(0x7f9d0cbf63553)}} }, /* 4*B */
  { {{UINT64_C(0x2bc4408a5bb33), UINT64_C(0x78ebdda05442), UINT64_C(0x2ffb112354123), UINT64_C(0x375ee8df5862d), UINT64_C(0x2945ccf146e20)}}, {{UINT64_C(0x182c3a447d6ba), UINT64_C(0x22964e536eff2), UINT64_C(0x192821f540053), UINT64_C(0x2f9f19e788e5c), UINT64_C(0x154a7e73eb1b5)}}, {{UINT64_C(0x3dbf1812a8285), UINT64_C(0xfa17ba3f9797), UINT64_C(0x6f69cb49c3820), UINT64_C(0x34d5a0db3858d), UINT64_C(0x43aabe696b3bb)}} }, /* 5*B */
  { {{UINT64_C(0x4eeeb77157131), UINT64_C(0x1201915f10741), UINT64_C(0x1669cda6c9c56), UINT64_C(0x45ec032db346d), UINT64_C(0x51e57bb6a2cc3)}}, {{UINT64_C(0x6b67b7d8ca4), UINT64_C(0x84fa44e72933), UINT64_C(0x1154ee55d6f8a), UINT64_C(0x4425d842e7390), UINT64_C(0x38b64c41ae417)}}, {{UINT64_C(0x4326702ea4b71), UINT64_C(0x6834376030b5), UINT64_C(0xef0512f9c380), UINT64_C(0xf1a9f2512584), UINT64_C(0x10b8e91a9f0d6)}} }, /* 6*B */
  { {{UINT64_C(0x25cd0944ea3bf), UINT64_C(0x75673b81a4d63), UINT64_C(0x150b925d1c0d4), UINT64_C(0x13f38d9294114), UINT64_C(0x461bea69283c9)}}, {{UINT64_C(0x72c9aaa3221b1), UINT64_C(0x267774474f74d), UINT64_C(0x64b0e9b28085), UINT64_C(0x3f04ef53b27c9), UINT64_C(0x1d6edd5d2e531)}}, {{UINT64_C(0x36dc801b8b3a2), UINT64_C(0xe0a7d4935e30), UINT64_C(0x1deb7cecc0d7d), UINT64_C(0x53a94e20dd2c), UINT64_C(0x7a9fbb1c6a0f9)}} }, /* 7*B */
  { {{UINT64_C(0x7596604dd3e8f), UINT64_C(0x6fc510e058b36), UINT64_C(0x3670c8db2cc0d), UINT64_C(0x297d899ce332f), UINT64_C(0x915e76061bce)}}, {{UINT64_C(0x75dedf39234d9), UINT64_C(0x1c36ab1f3c54), UINT64_C(0xf08fee58f5da), UINT64_C(0xe19613a0d637), UINT64_C(0x3a9024a1320e0)}}, {{UINT64_C(0x1f5d9c9a2911a), UINT64_C(0x7117994fafcf8), UINT64_C(0x2d8a8cae28dc5), UINT64_C(0x74ab1b2090c87), UINT64_C(0x26907c5c2ecc4)}} }, /* 8*B */
  { {{UINT64_C(0x6678aa6a8632f), UINT64_C(0x5ea3788d8b365), UINT64_C(0x21bd6d6994279), UINT64_C(0x7ace75919e4e3), UINT64_C(0x34b9ed338add7)}}, {{UINT64_C(0x6217e039d8064), UINT64_C(0x6dea408337e6d), UINT64_C(0x57ac112628206), UINT64_C(0x647cb65e30473), UINT64_C(0x49c05a51fadc9)}}, {{UINT64_C(0x4e8bf9045af1b), UINT64_C(0x514e33a45e0d6), UINT64_C(0x7533c5b8bfe0f), UINT64_C(0x583557b7e14c9), UINT64_C(0x73c172021b008)}} }, /* 9*B */
  { {{UINT64_C(0x593d2b360748e), UINT64_C(0x282c2fc0affe3), UINT64_C(0x555191917d4d3), UINT64_C(0xf686aa81b1cd), UINT64_C(0x43ac7628aae59)}}, {{UINT64_C(0x3558e227081dd), UINT64_C(0x6ccb53e05eebe), UINT64_C(0x770e56013e060), UINT64_C(0x3814239cba2fa), UINT64_C(0x353832c4950b)}}, {{UINT64_C(0x52ae403d0f8d8), UINT64_C(0x17a7e0c681a07), UINT64_C(0x4c6d424743073), UINT64_C(0x673ff8b4f87b3), UINT64_C(0xec62af470bf4)}} }, /* 10*B */
  { {{UINT64_C(0x700848a802ade), UINT64_C(0x1e04605c4e5f7), UINT64_C(0x5c0d01b9767fb), UINT64_C(0x7d7889f42388b), UINT64_C(0x4275aae2546d8)}}, {{UINT64_C(0x75b0249864348), UINT64_C(0x52ee11070262b), UINT64_C(0x237ae54fb5acd), UINT64_C(0x3bfd1d03aaab5), UINT64_C(0x18ab598029d5c)}}, {{UINT64_C(0x32cc5fd6089e9), UINT64_C(0x426505c949b05), UINT64_C(0x46a18880c7ad2), UINT64_C(0x4a4221888ccda), UINT64_C(0x3dc65522b53df)}} }, /* 11*B */
  { {{UINT64_C(0x58042a71e7539), UINT64_C(0x2fb069a353c46), UINT64_C(0x69be4e2378f7), UINT64_C(0x6ac22f66e9738), UINT64_C(0x78aafde8d3cd)}}, {{UINT64_C(0x78375b53d54b9), UINT64_C(0x219964b6490ad), UINT64_C(0x3576f748ecafe), UINT64_C(0x176c426fdb72b), UINT64_C(0x7956ece28a602)}}, {{UINT64_C(0x594d87f944553), UINT64_C(0x47449c3017dd4), UINT64_C(0x25d9187d9b368), UINT64_C(0x637fe5ac4d7a), UINT64_C(0x37c6a5151c83d)}} }, /* 12*B */
  { {{UINT64_C(0xc222a2007f6d), UINT64_C(0x356b79bdb77ee), UINT64_C(0x41ee81efe12ce), UINT64_C(0x120a9bd07097d), UINT64_C(0x234fd7eec346f)}}, {{UINT64_C(0x7013b327fbf93), UINT64_C(0x1336eeded6a0d), UINT64_C(0x2b565a2bbf3af), UINT64_C(0x253ce89591955), UINT64_C(0x267882d17602)}}, {{UINT64_C(0xa119732ea378), UINT64_C(0x63bf1ba8e2a6c), UINT64_C(0x69f94cc90df9a), UINT64_C(0x431d1779bfc48), UINT64_C(0x497ba6fdaa097)}} }, /* 13*B */
  { {{UINT64_C(0x70ec3f213df2), UINT64_C(0xafdf530e4df), UINT64_C(0x206f756009dff), UINT64_C(0x3180d23a60214), UINT64_C(0x6eaf60b2464d1)}}, {{UINT64_C(0x38a44d4171280), UINT64_C(0x1fb6f94663bfb), UINT64_C(0x3b11ea739a6c8), UINT64_C(0x6908972b78b7), UINT64_C(0x2df0ea2c5b3c8)}}, {{UINT64_C(0x1c5877a1e1b82), UINT64_C(0x5b45537ea92d4), UINT64_C(0x32c6eabc08e5f), UINT64_C(0x649ce0fefb81f), UINT64_C(0x24bf7e3cd8ba9)}} }, /* 14*B */
  { {{UINT64_C(0x6cc0313cfeaa0), UINT64_C(0x1a313848da499), UINT64_C(0x7cb534219230a), UINT64_C(0x39596dedefd60), UINT64_C(0x61e22917f12de)}}, {{UINT64_C(0x3cd86468ccf0b), UINT64_C(0x48553221ac081), UINT64_C(0x6c9464b4e0a6e), UINT64_C(0x75fba84180403), UINT64_C(0x43b5cd4218d05)}}, {{UINT64_C(0x2762f9bd0b516), UINT64_C(0x1c6e7fbddcbb3), UINT64_C(0x75909c3ace2bd), UINT64_C(0x42101972d3ec9), UINT64_C(0x511d61210ae4d)}} } /* 15*B */
};


int crypto_scalarmult(unsigned char *ss, const unsigned char *sk, const unsigned char *pk)
{
  group_ge table[16];
  group_ge acc, selected;
  unsigned char t[32];
  int i, j;

  for(i=0;i<32;i+=4) {
    t[i] = sk[i];
    t[i+1] = sk[i+1];
    t[i+2] = sk[i+2];
    t[i+3] = sk[i+3]; 
  }

  t[0] &= 248;
  t[31] &= 127;
  t[31] |= 64;

  if (group_ge_unpack(&table[1], pk)) return -1;

  /* Precompute 0P through 15P. The table is local so calls remain reentrant. */
  table[0] = group_ge_neutral;
  for (i = 2; i < 16; ++i)
    group_ge_add(&table[i], &table[i - 1], &table[1]);

  /* Process 64 four-bit windows, scanning the full table for every digit. */
  acc = group_ge_neutral;
  for (i = 63; i >= 0; --i) {
    unsigned char digit = (unsigned char) ((t[(i * 4) >> 3] >> ((i * 4) & 7)) & 15);

    selected = table[0];
    for (j = 1; j < 16; ++j) {
      unsigned char match = ct_equal_u8(digit, (unsigned char)j);
      fe25519_cmov(&selected.x, &table[j].x, match);
      fe25519_cmov(&selected.y, &table[j].y, match);
      fe25519_cmov(&selected.z, &table[j].z, match);
      fe25519_cmov(&selected.t, &table[j].t, match);
    }
    if (i != 63) {
      group_ge_double(&acc, &acc);
      group_ge_double(&acc, &acc);
      group_ge_double(&acc, &acc);
      group_ge_double(&acc, &acc);
    }


    group_ge_add(&acc, &acc, &selected);
  }

  group_ge_pack(ss, &acc);
  return 0;
}

int crypto_scalarmult_base(unsigned char *pk, const unsigned char *sk)
{
  group_ge acc;
  group_ge_cached selected;
  unsigned char t[32];
  int i, j;

  for(i=0;i<32;i+=4) {
    t[i] = sk[i];
    t[i+1] = sk[i+1];
    t[i+2] = sk[i+2];
    t[i+3] = sk[i+3]; 
  }

  t[0] &= 248;
  t[31] &= 127;
  t[31] |= 64;

  /* Process four bits at a time, scanning every precomputed entry so
   * selection remains constant-time with respect to the secret scalar. */
  acc = group_ge_neutral;
  for(i = 63; i >= 0; i--)
  {
    unsigned char digit = (unsigned char)((t[(i * 4) >> 3] >> ((i * 4) & 7)) & 15);
    selected = base_table[0];
    /* Entry 0 is the neutral cached point, already in selected. */
    for(j = 1; j < 16; j++) {
      unsigned char match = ct_equal_u8(digit, (unsigned char)j);
      fe25519_cmov(&selected.y_plus_x, &base_table[j].y_plus_x, match);
      fe25519_cmov(&selected.y_minus_x, &base_table[j].y_minus_x, match);
      fe25519_cmov(&selected.t2d, &base_table[j].t2d, match);
    }
    if(i != 63) {
      group_ge_double(&acc, &acc);
      group_ge_double(&acc, &acc);
      group_ge_double(&acc, &acc);
      group_ge_double(&acc, &acc);
    }
    group_ge_add_cached(&acc, &acc, &selected);
  }
  group_ge_pack(pk, &acc);
  return 0;
}


