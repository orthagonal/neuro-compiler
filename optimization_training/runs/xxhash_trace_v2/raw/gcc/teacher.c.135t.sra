
;; Function XXH32_consumeLong (XXH32_consumeLong, funcdef_no=16, decl_uid=2634, cgraph_uid=17, symbol_order=16)

__attribute__((returns_nonnull, unused))
const xxh_u8 * XXH32_consumeLong (xxh_u32 * restrict acc, const xxh_u8 * restrict input, size_t len, XXH_alignment align)
{
  xxh_u32 acc;
  xxh_u32 acc;
  xxh_u32 acc;
  xxh_u32 acc;
  const xxh_u8 * const limit;
  unsigned int _4;
  unsigned int _14;
  unsigned int _16;
  unsigned int _17;
  unsigned int _23;
  unsigned int _29;
  unsigned int _30;
  unsigned int _36;
  unsigned int _37;
  unsigned int _43;
  unsigned int _44;
  long unsigned int _47;
  unsigned int _50;
  unsigned int _51;
  unsigned int _57;
  unsigned int _58;
  unsigned int _64;
  unsigned int _65;
  unsigned int _71;
  unsigned int _72;
  unsigned int _78;
  unsigned int _79;
  unsigned int _85;
  unsigned int _86;

  <bb 2> [local count: 118111600]:
  _47 = len_8(D) + 18446744073709551601;
  limit_48 = input_7(D) + _47;
  if (input_7(D) == 0B)
    goto <bb 3>; [0.00%]
  else
    goto <bb 4>; [100.00%]

  <bb 3> [count: 0]:
  __builtin_unreachable ();

  <bb 4> [local count: 118111600]:
  if (len_8(D) <= 15)
    goto <bb 5>; [0.00%]
  else
    goto <bb 11>; [100.00%]

  <bb 5> [count: 0]:
  __builtin_unreachable ();

  <bb 11> [local count: 118111600]:

  <bb 6> [local count: 1073741824]:
  # input_5 = PHI <input_7(D)(11), input_25(12)>
  if (align_12(D) == 1)
    goto <bb 7>; [34.00%]
  else
    goto <bb 8>; [66.00%]

  <bb 7> [local count: 365072224]:
  _43 = MEM[(const xxh_unalign32 *)input_5];
  _85 = *acc_10(D);
  _86 = _43 * 2246822519;
  acc_87 = _85 + _86;
  acc_88 = acc_87 r>> 19;
  acc_89 = acc_88 * 2654435761;
  *acc_10(D) = acc_89;
  _36 = MEM[(const xxh_unalign32 *)input_5 + 4B];
  _71 = MEM[(xxh_u32 *)acc_10(D) + 4B];
  _72 = _36 * 2246822519;
  acc_73 = _71 + _72;
  acc_74 = acc_73 r>> 19;
  acc_75 = acc_74 * 2654435761;
  MEM[(xxh_u32 *)acc_10(D) + 4B] = acc_75;
  _29 = MEM[(const xxh_unalign32 *)input_5 + 8B];
  _57 = MEM[(xxh_u32 *)acc_10(D) + 8B];
  _58 = _29 * 2246822519;
  acc_59 = _57 + _58;
  acc_60 = acc_59 r>> 19;
  acc_61 = acc_60 * 2654435761;
  MEM[(xxh_u32 *)acc_10(D) + 8B] = acc_61;
  _17 = MEM[(const xxh_unalign32 *)input_5 + 12B];
  goto <bb 9>; [100.00%]

  <bb 8> [local count: 708669600]:
  _44 = MEM[(const xxh_u32 *)input_5];
  _78 = *acc_10(D);
  _79 = _44 * 2246822519;
  acc_80 = _78 + _79;
  acc_81 = acc_80 r>> 19;
  acc_82 = acc_81 * 2654435761;
  *acc_10(D) = acc_82;
  _37 = MEM[(const xxh_u32 *)input_5 + 4B];
  _64 = MEM[(xxh_u32 *)acc_10(D) + 4B];
  _65 = _37 * 2246822519;
  acc_66 = _64 + _65;
  acc_67 = acc_66 r>> 19;
  acc_68 = acc_67 * 2654435761;
  MEM[(xxh_u32 *)acc_10(D) + 4B] = acc_68;
  _30 = MEM[(const xxh_u32 *)input_5 + 8B];
  _50 = MEM[(xxh_u32 *)acc_10(D) + 8B];
  _51 = _30 * 2246822519;
  acc_52 = _50 + _51;
  acc_53 = acc_52 r>> 19;
  acc_54 = acc_53 * 2654435761;
  MEM[(xxh_u32 *)acc_10(D) + 8B] = acc_54;
  _16 = MEM[(const xxh_u32 *)input_5 + 12B];

  <bb 9> [local count: 1073741824]:
  # _14 = PHI <_17(7), _16(8)>
  _4 = MEM[(xxh_u32 *)acc_10(D) + 12B];
  _23 = _14 * 2246822519;
  acc_22 = _4 + _23;
  acc_20 = acc_22 r>> 19;
  acc_19 = acc_20 * 2654435761;
  MEM[(xxh_u32 *)acc_10(D) + 12B] = acc_19;
  input_25 = input_5 + 16;
  if (input_25 < limit_48)
    goto <bb 12>; [89.00%]
  else
    goto <bb 10>; [11.00%]

  <bb 12> [local count: 955630224]:
  goto <bb 6>; [100.00%]

  <bb 10> [local count: 118111600]:
  return input_25;

}



;; Function XXH32_finalize (XXH32_finalize, funcdef_no=18, decl_uid=2648, cgraph_uid=19, symbol_order=18)

__attribute__((pure))
xxh_u32 XXH32_finalize (xxh_u32 hash, const xxh_u8 * ptr, size_t len, XXH_alignment align)
{
  xxh_u32 hash;
  unsigned int _1;
  unsigned char _2;
  unsigned int _3;
  unsigned int _4;
  unsigned int _6;
  unsigned int _8;
  unsigned int _14;
  unsigned int _15;
  unsigned int _20;
  unsigned int _21;
  unsigned int _25;
  unsigned int _26;
  _Bool _39;
  _Bool _40;
  _Bool _41;
  long unsigned int _57;

  <bb 2> [local count: 268435456]:
  _41 = len_27(D) != 0;
  _40 = ptr_33(D) == 0B;
  _39 = _40 & _41;
  if (_39 != 0)
    goto <bb 3>; [0.00%]
  else
    goto <bb 4>; [100.00%]

  <bb 3> [count: 0]:
  __builtin_unreachable ();

  <bb 4> [local count: 268435456]:
  len_28 = len_27(D) & 15;
  _57 = len_27(D) & 12;
  if (_57 != 0)
    goto <bb 5>; [75.00%]
  else
    goto <bb 9>; [25.00%]

  <bb 5> [local count: 805306368]:
  # len_47 = PHI <len_19(8), len_28(4)>
  # hash_50 = PHI <hash_18(8), hash_29(D)(4)>
  # ptr_54 = PHI <ptr_17(8), ptr_33(D)(4)>
  if (align_13(D) == 1)
    goto <bb 6>; [34.00%]
  else
    goto <bb 7>; [66.00%]

  <bb 6> [local count: 273804168]:
  _26 = MEM[(const xxh_unalign32 *)ptr_54];
  goto <bb 8>; [100.00%]

  <bb 7> [local count: 531502200]:
  _14 = MEM[(const xxh_u32 *)ptr_54];

  <bb 8> [local count: 805306368]:
  # _20 = PHI <_26(6), _14(7)>
  _15 = _20 * 3266489917;
  hash_16 = _15 + hash_50;
  ptr_17 = ptr_54 + 4;
  _1 = hash_16 r>> 15;
  hash_18 = _1 * 668265263;
  len_19 = len_47 + 18446744073709551612;
  if (len_19 > 3)
    goto <bb 5>; [75.00%]
  else
    goto <bb 9>; [25.00%]

  <bb 9> [local count: 268435456]:
  # len_48 = PHI <len_19(8), len_28(4)>
  # hash_51 = PHI <hash_18(8), hash_29(D)(4)>
  # ptr_55 = PHI <ptr_17(8), ptr_33(D)(4)>
  if (len_48 != 0)
    goto <bb 10>; [75.00%]
  else
    goto <bb 11>; [25.00%]

  <bb 10> [local count: 805306368]:
  # len_49 = PHI <len_12(10), len_48(9)>
  # hash_52 = PHI <hash_23(10), hash_51(9)>
  # ptr_56 = PHI <ptr_24(10), ptr_55(9)>
  ptr_24 = ptr_56 + 1;
  _2 = *ptr_56;
  _3 = (unsigned int) _2;
  _25 = _3 * 374761393;
  hash_22 = _25 + hash_52;
  _4 = hash_22 r>> 21;
  hash_23 = _4 * 2654435761;
  len_12 = len_49 + 18446744073709551615;
  if (len_12 != 0)
    goto <bb 10>; [75.00%]
  else
    goto <bb 11>; [25.00%]

  <bb 11> [local count: 268435456]:
  # hash_53 = PHI <hash_23(10), hash_51(9)>
  _21 = hash_53 >> 15;
  hash_10 = _21 ^ hash_53;
  hash_11 = hash_10 * 2246822519;
  _8 = hash_11 >> 13;
  hash_9 = _8 ^ hash_11;
  hash_5 = hash_9 * 3266489917;
  _6 = hash_5 >> 16;
  hash_7 = hash_5 ^ _6;
  return hash_7;

}



;; Function XXH64_consumeLong (XXH64_consumeLong, funcdef_no=37, decl_uid=2794, cgraph_uid=38, symbol_order=37)

__attribute__((returns_nonnull, unused))
const xxh_u8 * XXH64_consumeLong (xxh_u64 * restrict acc, const xxh_u8 * restrict input, size_t len, XXH_alignment align)
{
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 acc;
  const xxh_u8 * const limit;
  long unsigned int _10;
  long unsigned int _14;
  long unsigned int _16;
  long unsigned int _17;
  long long unsigned int _23;
  long unsigned int _29;
  long unsigned int _30;
  long unsigned int _36;
  long unsigned int _37;
  long unsigned int _43;
  long unsigned int _44;
  long unsigned int _47;
  long unsigned int _50;
  long long unsigned int _51;
  long unsigned int _57;
  long long unsigned int _58;
  long unsigned int _64;
  long long unsigned int _65;
  long unsigned int _71;
  long long unsigned int _72;
  long unsigned int _78;
  long long unsigned int _79;
  long unsigned int _85;
  long long unsigned int _86;

  <bb 2> [local count: 118111600]:
  _47 = len_4(D) + 18446744073709551585;
  limit_48 = input_3(D) + _47;
  if (input_3(D) == 0B)
    goto <bb 3>; [0.00%]
  else
    goto <bb 4>; [100.00%]

  <bb 3> [count: 0]:
  __builtin_unreachable ();

  <bb 4> [local count: 118111600]:
  if (len_4(D) <= 31)
    goto <bb 5>; [0.00%]
  else
    goto <bb 11>; [100.00%]

  <bb 5> [count: 0]:
  __builtin_unreachable ();

  <bb 11> [local count: 118111600]:

  <bb 6> [local count: 1073741824]:
  # input_1 = PHI <input_25(12), input_3(D)(11)>
  if (align_12(D) == 1)
    goto <bb 7>; [34.00%]
  else
    goto <bb 8>; [66.00%]

  <bb 7> [local count: 365072224]:
  _43 = MEM[(const xxh_unalign64 *)input_1];
  _85 = *acc_6(D);
  _86 = _43 * 14029467366897019727;
  acc_87 = _85 + _86;
  acc_88 = acc_87 r>> 33;
  acc_89 = acc_88 * 11400714785074694791;
  *acc_6(D) = acc_89;
  _36 = MEM[(const xxh_unalign64 *)input_1 + 8B];
  _71 = MEM[(xxh_u64 *)acc_6(D) + 8B];
  _72 = _36 * 14029467366897019727;
  acc_73 = _71 + _72;
  acc_74 = acc_73 r>> 33;
  acc_75 = acc_74 * 11400714785074694791;
  MEM[(xxh_u64 *)acc_6(D) + 8B] = acc_75;
  _29 = MEM[(const xxh_unalign64 *)input_1 + 16B];
  _57 = MEM[(xxh_u64 *)acc_6(D) + 16B];
  _58 = _29 * 14029467366897019727;
  acc_59 = _57 + _58;
  acc_60 = acc_59 r>> 33;
  acc_61 = acc_60 * 11400714785074694791;
  MEM[(xxh_u64 *)acc_6(D) + 16B] = acc_61;
  _17 = MEM[(const xxh_unalign64 *)input_1 + 24B];
  goto <bb 9>; [100.00%]

  <bb 8> [local count: 708669600]:
  _44 = MEM[(const xxh_u64 *)input_1];
  _78 = *acc_6(D);
  _79 = _44 * 14029467366897019727;
  acc_80 = _78 + _79;
  acc_81 = acc_80 r>> 33;
  acc_82 = acc_81 * 11400714785074694791;
  *acc_6(D) = acc_82;
  _37 = MEM[(const xxh_u64 *)input_1 + 8B];
  _64 = MEM[(xxh_u64 *)acc_6(D) + 8B];
  _65 = _37 * 14029467366897019727;
  acc_66 = _64 + _65;
  acc_67 = acc_66 r>> 33;
  acc_68 = acc_67 * 11400714785074694791;
  MEM[(xxh_u64 *)acc_6(D) + 8B] = acc_68;
  _30 = MEM[(const xxh_u64 *)input_1 + 16B];
  _50 = MEM[(xxh_u64 *)acc_6(D) + 16B];
  _51 = _30 * 14029467366897019727;
  acc_52 = _50 + _51;
  acc_53 = acc_52 r>> 33;
  acc_54 = acc_53 * 11400714785074694791;
  MEM[(xxh_u64 *)acc_6(D) + 16B] = acc_54;
  _16 = MEM[(const xxh_u64 *)input_1 + 24B];

  <bb 9> [local count: 1073741824]:
  # _14 = PHI <_17(7), _16(8)>
  _10 = MEM[(xxh_u64 *)acc_6(D) + 24B];
  _23 = _14 * 14029467366897019727;
  acc_22 = _10 + _23;
  acc_20 = acc_22 r>> 33;
  acc_19 = acc_20 * 11400714785074694791;
  MEM[(xxh_u64 *)acc_6(D) + 24B] = acc_19;
  input_25 = input_1 + 32;
  if (input_25 < limit_48)
    goto <bb 12>; [89.00%]
  else
    goto <bb 10>; [11.00%]

  <bb 12> [local count: 955630224]:
  goto <bb 6>; [100.00%]

  <bb 10> [local count: 118111600]:
  return input_25;

}



;; Function XXH64_mergeAccs (XXH64_mergeAccs, funcdef_no=38, decl_uid=2807, cgraph_uid=39, symbol_order=38)

__attribute__((pure, unused))
xxh_u64 XXH64_mergeAccs (const xxh_u64 * acc)
{
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 h64;
  long unsigned int _1;
  long unsigned int _2;
  long unsigned int _3;
  long unsigned int _4;
  long unsigned int _5;
  long unsigned int _6;
  long unsigned int _7;
  long unsigned int _8;
  long unsigned int _9;
  long unsigned int _10;
  long long unsigned int _17;
  long long unsigned int _18;
  long long unsigned int _20;
  long long unsigned int _24;
  long long unsigned int _26;
  long long unsigned int _30;
  long long unsigned int _32;
  long long unsigned int _36;

  <bb 2> [local count: 1073741824]:
  _1 = *acc_11(D);
  _2 = _1 r>> 63;
  _3 = MEM[(const xxh_u64 *)acc_11(D) + 8B];
  _4 = _3 r>> 57;
  _5 = _2 + _4;
  _6 = MEM[(const xxh_u64 *)acc_11(D) + 16B];
  _7 = _6 r>> 52;
  _8 = _5 + _7;
  _9 = MEM[(const xxh_u64 *)acc_11(D) + 24B];
  _10 = _9 r>> 46;
  h64_13 = _8 + _10;
  _32 = _1 * 14029467366897019727;
  acc_33 = _32 r>> 33;
  acc_34 = acc_33 * 11400714785074694791;
  acc_35 = h64_13 ^ acc_34;
  _36 = acc_35 * 11400714785074694791;
  acc_37 = _36 + 9650029242287828579;
  _26 = _3 * 14029467366897019727;
  acc_27 = _26 r>> 33;
  acc_28 = acc_27 * 11400714785074694791;
  acc_29 = acc_28 ^ acc_37;
  _30 = acc_29 * 11400714785074694791;
  acc_31 = _30 + 9650029242287828579;
  _20 = _6 * 14029467366897019727;
  acc_21 = _20 r>> 33;
  acc_22 = acc_21 * 11400714785074694791;
  acc_23 = acc_22 ^ acc_31;
  _24 = acc_23 * 11400714785074694791;
  acc_25 = _24 + 9650029242287828579;
  _17 = _9 * 14029467366897019727;
  acc_16 = _17 r>> 33;
  acc_15 = acc_16 * 11400714785074694791;
  acc_14 = acc_15 ^ acc_25;
  _18 = acc_14 * 11400714785074694791;
  acc_19 = _18 + 9650029242287828579;
  return acc_19;

}



;; Function XXH64_finalize (XXH64_finalize, funcdef_no=39, decl_uid=2819, cgraph_uid=40, symbol_order=39)

__attribute__((pure))
xxh_u64 XXH64_finalize (xxh_u64 hash, const xxh_u8 * ptr, size_t len, XXH_alignment align)
{
  xxh_u64 hash;
  xxh_u64 acc;
  long unsigned int _1;
  long long unsigned int _2;
  long long unsigned int _3;
  long unsigned int _4;
  long long unsigned int _5;
  unsigned char _6;
  long long unsigned int _7;
  long unsigned int _8;
  long long unsigned int _21;
  long long unsigned int _26;
  long long unsigned int _28;
  long unsigned int _41;
  long unsigned int _42;
  long unsigned int _43;
  unsigned int _44;
  unsigned int _45;
  unsigned int _46;
  long unsigned int _47;
  long unsigned int _50;
  long unsigned int _53;
  _Bool _56;
  _Bool _57;
  _Bool _58;
  long unsigned int _74;

  <bb 2> [local count: 268435456]:
  _58 = len_16(D) != 0;
  _57 = ptr_15(D) == 0B;
  _56 = _57 & _58;
  if (_56 != 0)
    goto <bb 3>; [0.00%]
  else
    goto <bb 4>; [100.00%]

  <bb 3> [count: 0]:
  __builtin_unreachable ();

  <bb 4> [local count: 268435456]:
  len_17 = len_16(D) & 31;
  _74 = len_16(D) & 24;
  if (_74 != 0)
    goto <bb 5>; [75.00%]
  else
    goto <bb 9>; [25.00%]

  <bb 5> [local count: 805306368]:
  # hash_64 = PHI <hash_36(8), hash_18(D)(4)>
  # ptr_68 = PHI <ptr_34(8), ptr_15(D)(4)>
  # len_71 = PHI <len_37(8), len_17(4)>
  if (align_20(D) == 1)
    goto <bb 6>; [34.00%]
  else
    goto <bb 7>; [66.00%]

  <bb 6> [local count: 273804168]:
  _41 = MEM[(const xxh_unalign64 *)ptr_68];
  goto <bb 8>; [100.00%]

  <bb 7> [local count: 531502200]:
  _42 = MEM[(const xxh_u64 *)ptr_68];

  <bb 8> [local count: 805306368]:
  # _43 = PHI <_41(6), _42(7)>
  _26 = _43 * 14029467366897019727;
  acc_33 = _26 r>> 33;
  acc_32 = acc_33 * 11400714785074694791;
  ptr_34 = ptr_68 + 8;
  hash_35 = hash_64 ^ acc_32;
  _1 = hash_35 r>> 37;
  _2 = _1 * 11400714785074694791;
  hash_36 = _2 + 9650029242287828579;
  len_37 = len_71 + 18446744073709551608;
  if (len_37 > 7)
    goto <bb 5>; [75.00%]
  else
    goto <bb 9>; [25.00%]

  <bb 9> [local count: 268435456]:
  # hash_65 = PHI <hash_36(8), hash_18(D)(4)>
  # ptr_69 = PHI <ptr_34(8), ptr_15(D)(4)>
  # len_72 = PHI <len_37(8), len_17(4)>
  if (len_72 > 3)
    goto <bb 10>; [50.00%]
  else
    goto <bb 14>; [50.00%]

  <bb 10> [local count: 134217728]:
  if (align_20(D) == 1)
    goto <bb 11>; [34.00%]
  else
    goto <bb 12>; [66.00%]

  <bb 11> [local count: 45634028]:
  _44 = MEM[(const xxh_unalign32 *)ptr_69];
  goto <bb 13>; [100.00%]

  <bb 12> [local count: 88583700]:
  _45 = MEM[(const xxh_u32 *)ptr_69];

  <bb 13> [local count: 134217728]:
  # _46 = PHI <_44(11), _45(12)>
  _3 = (long long unsigned int) _46;
  _21 = _3 * 11400714785074694791;
  hash_22 = hash_65 ^ _21;
  ptr_23 = ptr_69 + 4;
  _4 = hash_22 r>> 41;
  _5 = _4 * 14029467366897019727;
  hash_24 = _5 + 1609587929392839161;
  len_25 = len_72 + 18446744073709551612;

  <bb 14> [local count: 268435456]:
  # hash_40 = PHI <hash_65(9), hash_24(13)>
  # ptr_39 = PHI <ptr_69(9), ptr_23(13)>
  # len_38 = PHI <len_72(9), len_25(13)>
  if (len_38 != 0)
    goto <bb 15>; [75.00%]
  else
    goto <bb 16>; [25.00%]

  <bb 15> [local count: 805306368]:
  # hash_66 = PHI <hash_30(15), hash_40(14)>
  # ptr_70 = PHI <ptr_27(15), ptr_39(14)>
  # len_73 = PHI <len_31(15), len_38(14)>
  ptr_27 = ptr_70 + 1;
  _6 = *ptr_70;
  _7 = (long long unsigned int) _6;
  _28 = _7 * 2870177450012600261;
  hash_29 = hash_66 ^ _28;
  _8 = hash_29 r>> 53;
  hash_30 = _8 * 11400714785074694791;
  len_31 = len_73 + 18446744073709551615;
  if (len_31 != 0)
    goto <bb 15>; [75.00%]
  else
    goto <bb 16>; [25.00%]

  <bb 16> [local count: 268435456]:
  # hash_67 = PHI <hash_30(15), hash_40(14)>
  _47 = hash_67 >> 33;
  hash_48 = hash_67 ^ _47;
  hash_49 = hash_48 * 14029467366897019727;
  _50 = hash_49 >> 29;
  hash_51 = hash_49 ^ _50;
  hash_52 = hash_51 * 1609587929392839161;
  _53 = hash_52 >> 32;
  hash_54 = hash_52 ^ _53;
  return hash_54;

}



;; Function XXH_versionNumber (XXH_versionNumber, funcdef_no=12, decl_uid=2172, cgraph_uid=13, symbol_order=12)

__attribute__((const))
unsigned int XXH_versionNumber ()
{
  <bb 2> [local count: 1073741824]:
  return 803;

}



;; Function XXH32 (XXH32, funcdef_no=20, decl_uid=2281, cgraph_uid=21, symbol_order=20)

Created a replacement for acc offset: 0, size: 32: accD.3503
Created a replacement for acc offset: 32, size: 32: acc$4D.3504
Created a replacement for acc offset: 64, size: 32: acc$8D.3505
Created a replacement for acc offset: 96, size: 32: acc$12D.3506

Symbols to be put in SSA form
{ D.3503 D.3504 D.3505 D.3506 }
Incremental SSA update started at block: 0
Number of blocks in CFG: 12
Number of blocks to update: 11 ( 92%)


__attribute__((pure))
XXH32_hash_t XXH32 (const void * input, size_t len, XXH32_hash_t seed)
{
  unsigned int acc$12;
  unsigned int acc$8;
  unsigned int acc$4;
  unsigned int acc;
  xxh_u32 acc;
  xxh_u32 acc;
  xxh_u32 acc;
  xxh_u32 acc;
  const xxh_u8 * const limit;
  const xxh_u8 * restrict input;
  xxh_u32 acc[4];
  xxh_u32 h32;
  const xxh_u8 * input;
  unsigned int _6;
  unsigned int _7;
  unsigned int _8;
  unsigned int _11;
  unsigned int _13;
  unsigned int _14;
  unsigned int _16;
  unsigned int _17;
  unsigned int _19;
  unsigned int _20;
  unsigned int _22;
  long unsigned int _25;
  unsigned int _27;
  long unsigned int _28;
  unsigned int _31;
  unsigned int _33;
  unsigned int _35;
  unsigned int _39;
  unsigned int _41;
  unsigned int _43;
  unsigned int _47;
  unsigned int _49;
  unsigned int _51;
  unsigned int _55;
  unsigned int _57;
  unsigned int _59;

  <bb 2> [local count: 1073741824]:
  if (input_2(D) == 0B)
    goto <bb 3>; [30.00%]
  else
    goto <bb 5>; [70.00%]

  <bb 3> [local count: 322122544]:
  if (len_3(D) != 0)
    goto <bb 4>; [0.00%]
  else
    goto <bb 9>; [100.00%]

  <bb 4> [count: 0]:
  __builtin_unreachable ();

  <bb 5> [local count: 751619280]:
  if (len_3(D) > 15)
    goto <bb 6>; [33.00%]
  else
    goto <bb 9>; [67.00%]

  <bb 6> [local count: 248034361]:
  _6 = seed_4(D) + 606290984;
  acc_10 = _6;
  _7 = seed_4(D) + 2246822519;
  acc$4_74 = _7;
  acc$8_9 = seed_4(D);
  _8 = seed_4(D) + 1640531535;
  acc$12_5 = _8;
  _28 = len_3(D) + 18446744073709551601;
  limit_29 = input_2(D) + _28;

  <bb 7> [local count: 2254857839]:
  # input_30 = PHI <input_2(D)(6), input_63(11)>
  # acc_76 = PHI <acc_10(6), acc_58(11)>
  # acc$4_18 = PHI <acc$4_74(6), acc$4_50(11)>
  # acc$8_15 = PHI <acc$8_9(6), acc$8_42(11)>
  # acc$12_12 = PHI <acc$12_5(6), acc$12_34(11)>
  _31 = MEM[(const xxh_unalign32 *)input_30];
  _33 = acc_76;
  _35 = _31 * 2246822519;
  acc_36 = _33 + _35;
  acc_37 = acc_36 r>> 19;
  acc_38 = acc_37 * 2654435761;
  acc_58 = acc_38;
  _39 = MEM[(const xxh_unalign32 *)input_30 + 4B];
  _41 = acc$4_18;
  _43 = _39 * 2246822519;
  acc_44 = _41 + _43;
  acc_45 = acc_44 r>> 19;
  acc_46 = acc_45 * 2654435761;
  acc$4_50 = acc_46;
  _47 = MEM[(const xxh_unalign32 *)input_30 + 8B];
  _49 = acc$8_15;
  _51 = _47 * 2246822519;
  acc_52 = _49 + _51;
  acc_53 = acc_52 r>> 19;
  acc_54 = acc_53 * 2654435761;
  acc$8_42 = acc_54;
  _55 = MEM[(const xxh_unalign32 *)input_30 + 12B];
  _57 = acc$12_12;
  _59 = _55 * 2246822519;
  acc_60 = _57 + _59;
  acc_61 = acc_60 r>> 19;
  acc_62 = acc_61 * 2654435761;
  acc$12_34 = acc_62;
  input_63 = input_30 + 16;
  if (limit_29 > input_63)
    goto <bb 11>; [89.00%]
  else
    goto <bb 8>; [11.00%]

  <bb 11> [local count: 2006823478]:
  goto <bb 7>; [100.00%]

  <bb 8> [local count: 248034361]:
  _11 = acc_38 r>> 31;
  _13 = acc_46 r>> 25;
  _14 = _11 + _13;
  _16 = acc_54 r>> 20;
  _17 = _14 + _16;
  _19 = acc_62 r>> 14;
  _20 = _17 + _19;
  acc ={v} {CLOBBER(eos)};
  goto <bb 10>; [100.00%]

  <bb 9> [local count: 825707463]:
  h32_21 = seed_4(D) + 374761393;

  <bb 10> [local count: 1073741824]:
  # input_26 = PHI <input_63(8), input_2(D)(9)>
  # h32_23 = PHI <_20(8), h32_21(9)>
  _22 = (unsigned int) len_3(D);
  h32_24 = _22 + h32_23;
  _25 = len_3(D) & 15;
  _27 = XXH32_finalize (h32_24, input_26, _25, 1);
  return _27;

}



;; Function XXH32_createState (XXH32_createState, funcdef_no=21, decl_uid=2285, cgraph_uid=22, symbol_order=21)

__attribute__((malloc))
struct XXH32_state_t * XXH32_createState ()
{
  void * _2;

  <bb 2> [local count: 1073741824]:
  _2 = malloc (48);
  return _2;

}



;; Function XXH32_freeState (XXH32_freeState, funcdef_no=22, decl_uid=2287, cgraph_uid=23, symbol_order=22)

XXH_errorcode XXH32_freeState (struct XXH32_state_t * statePtr)
{
  <bb 2> [local count: 1073741824]:
  free (statePtr_2(D));
  return 0;

}



;; Function XXH32_copyState (XXH32_copyState, funcdef_no=23, decl_uid=2290, cgraph_uid=24, symbol_order=23)

void XXH32_copyState (struct XXH32_state_t * dstState, const struct XXH32_state_t * srcState)
{
  <bb 2> [local count: 1073741824]:
  memcpy (dstState_2(D), srcState_3(D), 48);
  return;

}



;; Function XXH32_reset (XXH32_reset, funcdef_no=24, decl_uid=2293, cgraph_uid=25, symbol_order=24)

XXH_errorcode XXH32_reset (struct XXH32_state_t * statePtr, XXH32_hash_t seed)
{
  unsigned int _5;
  unsigned int _6;
  unsigned int _7;

  <bb 2> [local count: 1073741824]:
  memset (statePtr_1(D), 0, 48);
  _5 = seed_4(D) + 606290984;
  MEM[(xxh_u32 *)statePtr_1(D) + 8B] = _5;
  _6 = seed_4(D) + 2246822519;
  MEM[(xxh_u32 *)statePtr_1(D) + 12B] = _6;
  MEM[(xxh_u32 *)statePtr_1(D) + 16B] = seed_4(D);
  _7 = seed_4(D) + 1640531535;
  MEM[(xxh_u32 *)statePtr_1(D) + 20B] = _7;
  return 0;

}



;; Function XXH32_update (XXH32_update, funcdef_no=25, decl_uid=2297, cgraph_uid=26, symbol_order=25)

XXH_errorcode XXH32_update (struct XXH32_state_t * state, const void * input, size_t len)
{
  const xxh_u8 * const bEnd;
  const xxh_u8 * xinput;
  unsigned int _1;
  unsigned int _2;
  unsigned int _3;
  unsigned int _4;
  _Bool _5;
  _Bool _6;
  _Bool _7;
  unsigned int _8;
  unsigned int _9;
  unsigned int _10;
  long unsigned int _11;
  long unsigned int _12;
  unsigned char[16] * _13;
  void * _14;
  unsigned int _15;
  unsigned int _16;
  unsigned char[16] * _17;
  void * _18;
  unsigned int _19;
  long unsigned int _20;
  long unsigned int _21;
  XXH32_hash_t[4] * _22;
  long int _23;
  long unsigned int _24;
  XXH32_hash_t[4] * _25;
  long int _26;
  long unsigned int _27;
  unsigned char[16] * _28;
  unsigned int _29;

  <bb 2> [local count: 1073741822]:
  if (input_35(D) == 0B)
    goto <bb 3>; [18.09%]
  else
    goto <bb 5>; [81.91%]

  <bb 3> [local count: 194239896]:
  if (len_38(D) != 0)
    goto <bb 4>; [0.00%]
  else
    goto <bb 17>; [100.00%]

  <bb 4> [count: 0]:
  __builtin_unreachable ();

  <bb 5> [local count: 879501926]:
  _1 = state_37(D)->total_len_32;
  _2 = (unsigned int) len_38(D);
  _3 = _1 + _2;
  state_37(D)->total_len_32 = _3;
  _4 = state_37(D)->large_len;
  _5 = len_38(D) > 15;
  _6 = _3 > 15;
  _7 = _5 | _6;
  _8 = (unsigned int) _7;
  _9 = _4 | _8;
  state_37(D)->large_len = _9;
  _10 = state_37(D)->bufferedSize;
  if (_10 > 15)
    goto <bb 6>; [0.00%]
  else
    goto <bb 7>; [100.00%]

  <bb 6> [count: 0]:
  __builtin_unreachable ();

  <bb 7> [local count: 879501926]:
  _11 = (long unsigned int) _10;
  _12 = 16 - _11;
  if (_12 > len_38(D))
    goto <bb 8>; [20.24%]
  else
    goto <bb 9>; [79.76%]

  <bb 8> [local count: 178011189]:
  _13 = &state_37(D)->buffer;
  _14 = _13 + _11;
  memcpy (_14, input_35(D), len_38(D));
  _15 = state_37(D)->bufferedSize;
  _16 = _2 + _15;
  state_37(D)->bufferedSize = _16;
  goto <bb 17>; [100.00%]

  <bb 9> [local count: 701490738]:
  bEnd_41 = input_35(D) + len_38(D);
  if (_10 != 0)
    goto <bb 10>; [33.00%]
  else
    goto <bb 11>; [67.00%]

  <bb 10> [local count: 231491942]:
  _17 = &state_37(D)->buffer;
  _18 = _17 + _11;
  memcpy (_18, input_35(D), _12);
  _19 = state_37(D)->bufferedSize;
  _20 = (long unsigned int) _19;
  _21 = 16 - _20;
  xinput_42 = input_35(D) + _21;
  _22 = &state_37(D)->acc;
  XXH32_consumeLong (_22, _17, 16, 0);
  state_37(D)->bufferedSize = 0;

  <bb 11> [local count: 701490738]:
  # xinput_30 = PHI <input_35(D)(9), xinput_42(10)>
  if (xinput_30 > bEnd_41)
    goto <bb 12>; [0.00%]
  else
    goto <bb 13>; [100.00%]

  <bb 12> [count: 0]:
  __builtin_unreachable ();

  <bb 13> [local count: 701490738]:
  _23 = bEnd_41 - xinput_30;
  _24 = (long unsigned int) _23;
  if (_23 > 15)
    goto <bb 14>; [33.00%]
  else
    goto <bb 15>; [67.00%]

  <bb 14> [local count: 231491942]:
  _25 = &state_37(D)->acc;
  xinput_46 = XXH32_consumeLong (_25, xinput_30, _24, 1);

  <bb 15> [local count: 701490738]:
  # xinput_31 = PHI <xinput_30(13), xinput_46(14)>
  if (xinput_31 < bEnd_41)
    goto <bb 16>; [33.00%]
  else
    goto <bb 17>; [67.00%]

  <bb 16> [local count: 231491942]:
  _26 = bEnd_41 - xinput_31;
  _27 = (long unsigned int) _26;
  _28 = &state_37(D)->buffer;
  memcpy (_28, xinput_31, _27);
  _29 = (unsigned int) _26;
  state_37(D)->bufferedSize = _29;

  <bb 17> [local count: 1073741824]:
  return 0;

}



;; Function XXH32_digest (XXH32_digest, funcdef_no=26, decl_uid=2299, cgraph_uid=27, symbol_order=26)

__attribute__((pure))
XXH32_hash_t XXH32_digest (const struct XXH32_state_t * state)
{
  xxh_u32 h32;
  unsigned int _1;
  unsigned int _3;
  unsigned int _4;
  unsigned int _5;
  long unsigned int _6;
  const unsigned char[16] * _7;
  XXH32_hash_t _14;
  unsigned int _15;
  unsigned int _16;
  unsigned int _17;
  unsigned int _18;
  unsigned int _19;
  unsigned int _20;
  unsigned int _21;
  unsigned int _22;
  unsigned int _23;
  unsigned int _24;
  unsigned int _25;

  <bb 2> [local count: 1073741824]:
  _1 = state_10(D)->large_len;
  if (_1 != 0)
    goto <bb 3>; [50.00%]
  else
    goto <bb 4>; [50.00%]

  <bb 3> [local count: 536870912]:
  _15 = MEM[(const xxh_u32 *)state_10(D) + 8B];
  _16 = _15 r>> 31;
  _17 = MEM[(const xxh_u32 *)state_10(D) + 12B];
  _18 = _17 r>> 25;
  _19 = _16 + _18;
  _20 = MEM[(const xxh_u32 *)state_10(D) + 16B];
  _21 = _20 r>> 20;
  _22 = _19 + _21;
  _23 = MEM[(const xxh_u32 *)state_10(D) + 20B];
  _24 = _23 r>> 14;
  _25 = _22 + _24;
  goto <bb 5>; [100.00%]

  <bb 4> [local count: 536870912]:
  _3 = state_10(D)->acc[2];
  h32_11 = _3 + 374761393;

  <bb 5> [local count: 1073741824]:
  # h32_8 = PHI <_25(3), h32_11(4)>
  _4 = state_10(D)->total_len_32;
  h32_13 = _4 + h32_8;
  _5 = state_10(D)->bufferedSize;
  _6 = (long unsigned int) _5;
  _7 = &state_10(D)->buffer;
  _14 = XXH32_finalize (h32_13, _7, _6, 0);
  return _14;

}



;; Function XXH32_canonicalFromHash (XXH32_canonicalFromHash, funcdef_no=27, decl_uid=2305, cgraph_uid=28, symbol_order=27)

void XXH32_canonicalFromHash (struct XXH32_canonical_t * dst, XXH32_hash_t hash)
{
  unsigned int _1;

  <bb 2> [local count: 1073741824]:
  _1 = __builtin_bswap32 (hash_5(D));
  MEM <unsigned int> [(char * {ref-all})dst_3(D)] = _1;
  return;

}



;; Function XXH32_hashFromCanonical (XXH32_hashFromCanonical, funcdef_no=28, decl_uid=2307, cgraph_uid=29, symbol_order=28)

__attribute__((pure))
XXH32_hash_t XXH32_hashFromCanonical (const struct XXH32_canonical_t * src)
{
  unsigned int _3;
  unsigned int _4;

  <bb 2> [local count: 1073741824]:
  _3 = MEM[(const xxh_unalign32 *)src_2(D)];
  _4 = __builtin_bswap32 (_3);
  return _4;

}



;; Function XXH64 (XXH64, funcdef_no=41, decl_uid=2312, cgraph_uid=42, symbol_order=41)

Created a replacement for acc offset: 0, size: 64: accD.3584
Created a replacement for acc offset: 64, size: 64: acc$8D.3585
Created a replacement for acc offset: 128, size: 64: acc$16D.3586
Created a replacement for acc offset: 192, size: 64: acc$24D.3587

Symbols to be put in SSA form
{ D.3123 D.3584 D.3585 D.3586 D.3587 }
Incremental SSA update started at block: 0
Number of blocks in CFG: 12
Number of blocks to update: 11 ( 92%)


__attribute__((pure))
XXH64_hash_t XXH64 (const void * input, size_t len, XXH64_hash_t seed)
{
  long unsigned int acc$24;
  long unsigned int acc$16;
  long unsigned int acc$8;
  long unsigned int acc;
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 acc;
  const xxh_u8 * const limit;
  const xxh_u8 * restrict input;
  xxh_u64 acc[4];
  xxh_u64 h64;
  const xxh_u8 * input;
  long long unsigned int _6;
  long long unsigned int _7;
  long long unsigned int _8;
  long unsigned int _15;
  long unsigned int _16;
  long unsigned int _19;
  long unsigned int _21;
  long long unsigned int _23;
  long unsigned int _27;
  long unsigned int _29;
  long long unsigned int _31;
  long unsigned int _35;
  long unsigned int _37;
  long long unsigned int _39;
  long unsigned int _43;
  long unsigned int _45;
  long long unsigned int _47;

  <bb 2> [local count: 1073741824]:
  if (input_2(D) == 0B)
    goto <bb 3>; [30.00%]
  else
    goto <bb 5>; [70.00%]

  <bb 3> [local count: 322122544]:
  if (len_3(D) != 0)
    goto <bb 4>; [0.00%]
  else
    goto <bb 9>; [100.00%]

  <bb 4> [count: 0]:
  __builtin_unreachable ();

  <bb 5> [local count: 751619280]:
  if (len_3(D) > 31)
    goto <bb 6>; [33.00%]
  else
    goto <bb 9>; [67.00%]

  <bb 6> [local count: 248034361]:
  _6 = seed_4(D) + 6983438078262162902;
  acc_46 = _6;
  _7 = seed_4(D) + 14029467366897019727;
  acc$8_38 = _7;
  acc$16_30 = seed_4(D);
  _8 = seed_4(D) + 7046029288634856825;
  acc$24_22 = _8;
  _16 = len_3(D) + 18446744073709551585;
  limit_17 = input_2(D) + _16;

  <bb 7> [local count: 2254857839]:
  # input_18 = PHI <input_2(D)(6), input_51(11)>
  # acc_64 = PHI <acc_46(6), acc_44(11)>
  # acc$8_62 = PHI <acc$8_38(6), acc$8_36(11)>
  # acc$16_9 = PHI <acc$16_30(6), acc$16_28(11)>
  # acc$24_5 = PHI <acc$24_22(6), acc$24_20(11)>
  _19 = MEM[(const xxh_unalign64 *)input_18];
  _21 = acc_64;
  _23 = _19 * 14029467366897019727;
  acc_24 = _21 + _23;
  acc_25 = acc_24 r>> 33;
  acc_26 = acc_25 * 11400714785074694791;
  acc_44 = acc_26;
  _27 = MEM[(const xxh_unalign64 *)input_18 + 8B];
  _29 = acc$8_62;
  _31 = _27 * 14029467366897019727;
  acc_32 = _29 + _31;
  acc_33 = acc_32 r>> 33;
  acc_34 = acc_33 * 11400714785074694791;
  acc$8_36 = acc_34;
  _35 = MEM[(const xxh_unalign64 *)input_18 + 16B];
  _37 = acc$16_9;
  _39 = _35 * 14029467366897019727;
  acc_40 = _37 + _39;
  acc_41 = acc_40 r>> 33;
  acc_42 = acc_41 * 11400714785074694791;
  acc$16_28 = acc_42;
  _43 = MEM[(const xxh_unalign64 *)input_18 + 24B];
  _45 = acc$24_5;
  _47 = _43 * 14029467366897019727;
  acc_48 = _45 + _47;
  acc_49 = acc_48 r>> 33;
  acc_50 = acc_49 * 11400714785074694791;
  acc$24_20 = acc_50;
  input_51 = input_18 + 32;
  if (limit_17 > input_51)
    goto <bb 11>; [89.00%]
  else
    goto <bb 8>; [11.00%]

  <bb 11> [local count: 2006823478]:
  goto <bb 7>; [100.00%]

  <bb 8> [local count: 248034361]:
  MEM <xxh_u64> [(xxh_u64[4] *)&acc] = acc_44;
  MEM <xxh_u64> [(xxh_u64[4] *)&acc + 8B] = acc$8_36;
  MEM <xxh_u64> [(xxh_u64[4] *)&acc + 16B] = acc$16_28;
  MEM <xxh_u64> [(xxh_u64[4] *)&acc + 24B] = acc$24_20;
  h64_10 = XXH64_mergeAccs (&acc);
  acc_69 = MEM <xxh_u64> [(xxh_u64[4] *)&acc];
  acc$8_70 = MEM <xxh_u64> [(xxh_u64[4] *)&acc + 8B];
  acc$16_71 = MEM <xxh_u64> [(xxh_u64[4] *)&acc + 16B];
  acc$24_72 = MEM <xxh_u64> [(xxh_u64[4] *)&acc + 24B];
  goto <bb 10>; [100.00%]

  <bb 9> [local count: 825707463]:
  h64_11 = seed_4(D) + 2870177450012600261;

  <bb 10> [local count: 1073741824]:
  # input_14 = PHI <input_51(8), input_2(D)(9)>
  # h64_12 = PHI <h64_10(8), h64_11(9)>
  h64_13 = len_3(D) + h64_12;
  _15 = XXH64_finalize (h64_13, input_14, len_3(D), 1);
  return _15;

}



;; Function XXH64_createState (XXH64_createState, funcdef_no=42, decl_uid=2316, cgraph_uid=43, symbol_order=42)

__attribute__((malloc))
struct XXH64_state_t * XXH64_createState ()
{
  void * _2;

  <bb 2> [local count: 1073741824]:
  _2 = malloc (88);
  return _2;

}



;; Function XXH64_freeState (XXH64_freeState, funcdef_no=51, decl_uid=2318, cgraph_uid=44, symbol_order=43)

XXH_errorcode XXH64_freeState (struct XXH64_state_t * statePtr)
{
  <bb 2> [local count: 1073741824]:
  free (statePtr_2(D));
  return 0;

}



;; Function XXH64_copyState (XXH64_copyState, funcdef_no=44, decl_uid=2321, cgraph_uid=45, symbol_order=44)

void XXH64_copyState (struct XXH64_state_t * dstState, const struct XXH64_state_t * srcState)
{
  <bb 2> [local count: 1073741824]:
  memcpy (dstState_2(D), srcState_3(D), 88);
  return;

}



;; Function XXH64_reset (XXH64_reset, funcdef_no=45, decl_uid=2324, cgraph_uid=46, symbol_order=45)

XXH_errorcode XXH64_reset (struct XXH64_state_t * statePtr, XXH64_hash_t seed)
{
  long long unsigned int _5;
  long long unsigned int _6;
  long long unsigned int _7;

  <bb 2> [local count: 1073741824]:
  memset (statePtr_1(D), 0, 88);
  _5 = seed_4(D) + 6983438078262162902;
  MEM[(xxh_u64 *)statePtr_1(D) + 8B] = _5;
  _6 = seed_4(D) + 14029467366897019727;
  MEM[(xxh_u64 *)statePtr_1(D) + 16B] = _6;
  MEM[(xxh_u64 *)statePtr_1(D) + 24B] = seed_4(D);
  _7 = seed_4(D) + 7046029288634856825;
  MEM[(xxh_u64 *)statePtr_1(D) + 32B] = _7;
  return 0;

}



;; Function XXH64_update (XXH64_update, funcdef_no=46, decl_uid=2328, cgraph_uid=47, symbol_order=46)

XXH_errorcode XXH64_update (struct XXH64_state_t * state, const void * input, size_t len)
{
  const xxh_u8 * const bEnd;
  const xxh_u8 * xinput;
  long unsigned int _1;
  long unsigned int _2;
  unsigned int _3;
  long unsigned int _4;
  long unsigned int _5;
  unsigned char[32] * _6;
  void * _7;
  unsigned int _8;
  unsigned int _9;
  unsigned int _10;
  unsigned char[32] * _11;
  void * _12;
  unsigned int _13;
  long unsigned int _14;
  long unsigned int _15;
  XXH64_hash_t[4] * _16;
  long int _17;
  long unsigned int _18;
  XXH64_hash_t[4] * _19;
  long int _20;
  long unsigned int _21;
  unsigned char[32] * _22;
  unsigned int _23;

  <bb 2> [local count: 1073741822]:
  if (input_29(D) == 0B)
    goto <bb 3>; [18.09%]
  else
    goto <bb 5>; [81.91%]

  <bb 3> [local count: 194239896]:
  if (len_32(D) != 0)
    goto <bb 4>; [0.00%]
  else
    goto <bb 17>; [100.00%]

  <bb 4> [count: 0]:
  __builtin_unreachable ();

  <bb 5> [local count: 879501926]:
  _1 = state_31(D)->total_len;
  _2 = _1 + len_32(D);
  state_31(D)->total_len = _2;
  _3 = state_31(D)->bufferedSize;
  if (_3 > 32)
    goto <bb 6>; [0.00%]
  else
    goto <bb 7>; [100.00%]

  <bb 6> [count: 0]:
  __builtin_unreachable ();

  <bb 7> [local count: 879501926]:
  _4 = (long unsigned int) _3;
  _5 = 32 - _4;
  if (_5 > len_32(D))
    goto <bb 8>; [20.24%]
  else
    goto <bb 9>; [79.76%]

  <bb 8> [local count: 178011189]:
  _6 = &state_31(D)->buffer;
  _7 = _6 + _4;
  memcpy (_7, input_29(D), len_32(D));
  _8 = state_31(D)->bufferedSize;
  _9 = (unsigned int) len_32(D);
  _10 = _8 + _9;
  state_31(D)->bufferedSize = _10;
  goto <bb 17>; [100.00%]

  <bb 9> [local count: 701490738]:
  bEnd_34 = input_29(D) + len_32(D);
  if (_3 != 0)
    goto <bb 10>; [33.00%]
  else
    goto <bb 11>; [67.00%]

  <bb 10> [local count: 231491942]:
  _11 = &state_31(D)->buffer;
  _12 = _11 + _4;
  memcpy (_12, input_29(D), _5);
  _13 = state_31(D)->bufferedSize;
  _14 = (long unsigned int) _13;
  _15 = 32 - _14;
  xinput_35 = input_29(D) + _15;
  _16 = &state_31(D)->acc;
  XXH64_consumeLong (_16, _11, 32, 0);
  state_31(D)->bufferedSize = 0;

  <bb 11> [local count: 701490738]:
  # xinput_24 = PHI <input_29(D)(9), xinput_35(10)>
  if (xinput_24 > bEnd_34)
    goto <bb 12>; [0.00%]
  else
    goto <bb 13>; [100.00%]

  <bb 12> [count: 0]:
  __builtin_unreachable ();

  <bb 13> [local count: 701490738]:
  _17 = bEnd_34 - xinput_24;
  _18 = (long unsigned int) _17;
  if (_17 > 31)
    goto <bb 14>; [33.00%]
  else
    goto <bb 15>; [67.00%]

  <bb 14> [local count: 231491942]:
  _19 = &state_31(D)->acc;
  xinput_39 = XXH64_consumeLong (_19, xinput_24, _18, 1);

  <bb 15> [local count: 701490738]:
  # xinput_25 = PHI <xinput_24(13), xinput_39(14)>
  if (xinput_25 < bEnd_34)
    goto <bb 16>; [33.00%]
  else
    goto <bb 17>; [67.00%]

  <bb 16> [local count: 231491942]:
  _20 = bEnd_34 - xinput_25;
  _21 = (long unsigned int) _20;
  _22 = &state_31(D)->buffer;
  memcpy (_22, xinput_25, _21);
  _23 = (unsigned int) _20;
  state_31(D)->bufferedSize = _23;

  <bb 17> [local count: 1073741824]:
  return 0;

}



;; Function XXH64_digest (XXH64_digest, funcdef_no=47, decl_uid=2330, cgraph_uid=48, symbol_order=47)

__attribute__((pure))
XXH64_hash_t XXH64_digest (const struct XXH64_state_t * state)
{
  xxh_u64 h64;
  long unsigned int _1;
  const XXH64_hash_t[4] * _2;
  long unsigned int _3;
  const unsigned char[32] * _4;
  XXH64_hash_t _11;

  <bb 2> [local count: 1073741824]:
  _1 = state_7(D)->total_len;
  if (_1 > 31)
    goto <bb 3>; [50.00%]
  else
    goto <bb 4>; [50.00%]

  <bb 3> [local count: 536870912]:
  _2 = &state_7(D)->acc;
  h64_9 = XXH64_mergeAccs (_2);
  goto <bb 5>; [100.00%]

  <bb 4> [local count: 536870912]:
  _3 = state_7(D)->acc[2];
  h64_8 = _3 + 2870177450012600261;

  <bb 5> [local count: 1073741824]:
  # h64_5 = PHI <h64_9(3), h64_8(4)>
  h64_10 = _1 + h64_5;
  _4 = &state_7(D)->buffer;
  _11 = XXH64_finalize (h64_10, _4, _1, 0);
  return _11;

}



;; Function XXH64_canonicalFromHash (XXH64_canonicalFromHash, funcdef_no=48, decl_uid=2336, cgraph_uid=49, symbol_order=48)

void XXH64_canonicalFromHash (struct XXH64_canonical_t * dst, XXH64_hash_t hash)
{
  long unsigned int _1;

  <bb 2> [local count: 1073741824]:
  _1 = __builtin_bswap64 (hash_5(D));
  MEM <unsigned long> [(char * {ref-all})dst_3(D)] = _1;
  return;

}



;; Function XXH64_hashFromCanonical (XXH64_hashFromCanonical, funcdef_no=49, decl_uid=2338, cgraph_uid=50, symbol_order=49)

__attribute__((pure))
XXH64_hash_t XXH64_hashFromCanonical (const struct XXH64_canonical_t * src)
{
  long unsigned int _3;
  long unsigned int _4;

  <bb 2> [local count: 1073741824]:
  _3 = MEM[(const xxh_unalign64 *)src_2(D)];
  _4 = __builtin_bswap64 (_3);
  return _4;

}


