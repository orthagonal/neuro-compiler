
IPA constant propagation start:
Determining dynamic type for call: h64_9 = XXH64_mergeAccs (_2);
  Starting walk at: h64_9 = XXH64_mergeAccs (_2);
  instance pointer: _2  Outer instance pointer: state_7(D) offset: 64 (bits) vtbl reference: 
Determining dynamic type for call: _11 = XXH64_finalize (h64_10, _4, _1, 0);
  Starting walk at: _11 = XXH64_finalize (h64_10, _4, _1, 0);
  instance pointer: _4  Outer instance pointer: state_7(D) offset: 320 (bits) vtbl reference: 
Determining dynamic type for call: memcpy (_12, input_29(D), _5);
  Starting walk at: memcpy (_12, input_29(D), _5);
  instance pointer: _12  Outer instance pointer: _12 offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: memcpy (_12, input_29(D), _5);
  Starting walk at: memcpy (_12, input_29(D), _5);
  instance pointer: input_29(D)  Outer instance pointer: input_29(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: XXH64_consumeLong (_16, _11, 32, 0);
  Starting walk at: XXH64_consumeLong (_16, _11, 32, 0);
  instance pointer: _16  Outer instance pointer: state_31(D) offset: 64 (bits) vtbl reference: 
  Function call may change dynamic type:memcpy (_12, input_29(D), _5);
Determining dynamic type for call: XXH64_consumeLong (_16, _11, 32, 0);
  Starting walk at: XXH64_consumeLong (_16, _11, 32, 0);
  instance pointer: _11  Outer instance pointer: state_31(D) offset: 320 (bits) vtbl reference: 
  Function call may change dynamic type:memcpy (_12, input_29(D), _5);
Determining dynamic type for call: xinput_39 = XXH64_consumeLong (_19, xinput_24, _18, 1);
  Starting walk at: xinput_39 = XXH64_consumeLong (_19, xinput_24, _18, 1);
  instance pointer: _19  Outer instance pointer: state_31(D) offset: 64 (bits) vtbl reference: 
  Function call may change dynamic type:XXH64_consumeLong (_16, _11, 32, 0);
  Function call may change dynamic type:memcpy (_12, input_29(D), _5);
Determining dynamic type for call: xinput_39 = XXH64_consumeLong (_19, xinput_24, _18, 1);
  Starting walk at: xinput_39 = XXH64_consumeLong (_19, xinput_24, _18, 1);
  instance pointer: xinput_24  Outer instance pointer: xinput_24 offset: 0 (bits) vtbl reference: 
  Function call may change dynamic type:XXH64_consumeLong (_16, _11, 32, 0);
  Function call may change dynamic type:memcpy (_12, input_29(D), _5);
Determining dynamic type for call: memcpy (_22, xinput_25, _21);
  Starting walk at: memcpy (_22, xinput_25, _21);
  instance pointer: _22  Outer instance pointer: state_31(D) offset: 320 (bits) vtbl reference: 
  Function call may change dynamic type:memcpy (_12, input_29(D), _5);
Determining dynamic type for call: memcpy (_22, xinput_25, _21);
  Starting walk at: memcpy (_22, xinput_25, _21);
  instance pointer: xinput_25  Outer instance pointer: xinput_25 offset: 0 (bits) vtbl reference: 
  Function call may change dynamic type:XXH64_consumeLong (_16, _11, 32, 0);
  Function call may change dynamic type:memcpy (_12, input_29(D), _5);
  Function call may change dynamic type:xinput_39 = XXH64_consumeLong (_19, xinput_24, _18, 1);
Determining dynamic type for call: memcpy (_7, input_29(D), len_32(D));
  Starting walk at: memcpy (_7, input_29(D), len_32(D));
  instance pointer: _7  Outer instance pointer: _7 offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: memcpy (_7, input_29(D), len_32(D));
  Starting walk at: memcpy (_7, input_29(D), len_32(D));
  instance pointer: input_29(D)  Outer instance pointer: input_29(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: memset (statePtr_1(D), 0, 88);
  Starting walk at: memset (statePtr_1(D), 0, 88);
  instance pointer: statePtr_1(D)  Outer instance pointer: statePtr_1(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: memcpy (dstState_2(D), srcState_3(D), 88);
  Starting walk at: memcpy (dstState_2(D), srcState_3(D), 88);
  instance pointer: dstState_2(D)  Outer instance pointer: dstState_2(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: memcpy (dstState_2(D), srcState_3(D), 88);
  Starting walk at: memcpy (dstState_2(D), srcState_3(D), 88);
  instance pointer: srcState_3(D)  Outer instance pointer: srcState_3(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: free (statePtr_2(D));
  Starting walk at: free (statePtr_2(D));
  instance pointer: statePtr_2(D)  Outer instance pointer: statePtr_2(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: _5 = XXH64_endian_align (input_2(D), len_3(D), seed_4(D), 1);
  Starting walk at: _5 = XXH64_endian_align (input_2(D), len_3(D), seed_4(D), 1);
  instance pointer: input_2(D)  Outer instance pointer: input_2(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: input_11 = XXH64_consumeLong (&acc, input_4(D), len_5(D), align_9(D));
  Starting walk at: input_11 = XXH64_consumeLong (&acc, input_4(D), len_5(D), align_9(D));
  instance pointer: &acc  Outer instance pointer: acc offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: input_11 = XXH64_consumeLong (&acc, input_4(D), len_5(D), align_9(D));
  Starting walk at: input_11 = XXH64_consumeLong (&acc, input_4(D), len_5(D), align_9(D));
  instance pointer: input_4(D)  Outer instance pointer: input_4(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: h64_12 = XXH64_mergeAccs (&acc);
  Starting walk at: h64_12 = XXH64_mergeAccs (&acc);
  instance pointer: &acc  Outer instance pointer: acc offset: 0 (bits) vtbl reference: 
  Function call may change dynamic type:input_11 = XXH64_consumeLong (&acc, input_4(D), len_5(D), align_9(D));
Determining dynamic type for call: _15 = XXH64_finalize (h64_14, input_1, len_5(D), align_9(D));
  Starting walk at: _15 = XXH64_finalize (h64_14, input_1, len_5(D), align_9(D));
  instance pointer: input_1  Outer instance pointer: input_1 offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: h32_12 = XXH32_mergeAccs (_2);
  Starting walk at: h32_12 = XXH32_mergeAccs (_2);
  instance pointer: _2  Outer instance pointer: state_10(D) offset: 64 (bits) vtbl reference: 
Determining dynamic type for call: _14 = XXH32_finalize (h32_13, _7, _6, 0);
  Starting walk at: _14 = XXH32_finalize (h32_13, _7, _6, 0);
  instance pointer: _7  Outer instance pointer: state_10(D) offset: 192 (bits) vtbl reference: 
Determining dynamic type for call: memcpy (_18, input_35(D), _12);
  Starting walk at: memcpy (_18, input_35(D), _12);
  instance pointer: _18  Outer instance pointer: _18 offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: memcpy (_18, input_35(D), _12);
  Starting walk at: memcpy (_18, input_35(D), _12);
  instance pointer: input_35(D)  Outer instance pointer: input_35(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: XXH32_consumeLong (_22, _17, 16, 0);
  Starting walk at: XXH32_consumeLong (_22, _17, 16, 0);
  instance pointer: _22  Outer instance pointer: state_37(D) offset: 64 (bits) vtbl reference: 
  Function call may change dynamic type:memcpy (_18, input_35(D), _12);
Determining dynamic type for call: XXH32_consumeLong (_22, _17, 16, 0);
  Starting walk at: XXH32_consumeLong (_22, _17, 16, 0);
  instance pointer: _17  Outer instance pointer: state_37(D) offset: 192 (bits) vtbl reference: 
  Function call may change dynamic type:memcpy (_18, input_35(D), _12);
Determining dynamic type for call: xinput_46 = XXH32_consumeLong (_25, xinput_30, _24, 1);
  Starting walk at: xinput_46 = XXH32_consumeLong (_25, xinput_30, _24, 1);
  instance pointer: _25  Outer instance pointer: state_37(D) offset: 64 (bits) vtbl reference: 
  Function call may change dynamic type:XXH32_consumeLong (_22, _17, 16, 0);
  Function call may change dynamic type:memcpy (_18, input_35(D), _12);
Determining dynamic type for call: xinput_46 = XXH32_consumeLong (_25, xinput_30, _24, 1);
  Starting walk at: xinput_46 = XXH32_consumeLong (_25, xinput_30, _24, 1);
  instance pointer: xinput_30  Outer instance pointer: xinput_30 offset: 0 (bits) vtbl reference: 
  Function call may change dynamic type:XXH32_consumeLong (_22, _17, 16, 0);
  Function call may change dynamic type:memcpy (_18, input_35(D), _12);
Determining dynamic type for call: memcpy (_28, xinput_31, _27);
  Starting walk at: memcpy (_28, xinput_31, _27);
  instance pointer: _28  Outer instance pointer: state_37(D) offset: 192 (bits) vtbl reference: 
  Function call may change dynamic type:memcpy (_18, input_35(D), _12);
Determining dynamic type for call: memcpy (_28, xinput_31, _27);
  Starting walk at: memcpy (_28, xinput_31, _27);
  instance pointer: xinput_31  Outer instance pointer: xinput_31 offset: 0 (bits) vtbl reference: 
  Function call may change dynamic type:XXH32_consumeLong (_22, _17, 16, 0);
  Function call may change dynamic type:memcpy (_18, input_35(D), _12);
  Function call may change dynamic type:xinput_46 = XXH32_consumeLong (_25, xinput_30, _24, 1);
Determining dynamic type for call: memcpy (_14, input_35(D), len_38(D));
  Starting walk at: memcpy (_14, input_35(D), len_38(D));
  instance pointer: _14  Outer instance pointer: _14 offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: memcpy (_14, input_35(D), len_38(D));
  Starting walk at: memcpy (_14, input_35(D), len_38(D));
  instance pointer: input_35(D)  Outer instance pointer: input_35(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: memset (statePtr_1(D), 0, 48);
  Starting walk at: memset (statePtr_1(D), 0, 48);
  instance pointer: statePtr_1(D)  Outer instance pointer: statePtr_1(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: memcpy (dstState_2(D), srcState_3(D), 48);
  Starting walk at: memcpy (dstState_2(D), srcState_3(D), 48);
  instance pointer: dstState_2(D)  Outer instance pointer: dstState_2(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: memcpy (dstState_2(D), srcState_3(D), 48);
  Starting walk at: memcpy (dstState_2(D), srcState_3(D), 48);
  instance pointer: srcState_3(D)  Outer instance pointer: srcState_3(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: free (statePtr_2(D));
  Starting walk at: free (statePtr_2(D));
  instance pointer: statePtr_2(D)  Outer instance pointer: statePtr_2(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: _5 = XXH32_endian_align (input_2(D), len_3(D), seed_4(D), 1);
  Starting walk at: _5 = XXH32_endian_align (input_2(D), len_3(D), seed_4(D), 1);
  instance pointer: input_2(D)  Outer instance pointer: input_2(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: input_13 = XXH32_consumeLong (&acc, input_6(D), len_7(D), align_11(D));
  Starting walk at: input_13 = XXH32_consumeLong (&acc, input_6(D), len_7(D), align_11(D));
  instance pointer: &acc  Outer instance pointer: acc offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: input_13 = XXH32_consumeLong (&acc, input_6(D), len_7(D), align_11(D));
  Starting walk at: input_13 = XXH32_consumeLong (&acc, input_6(D), len_7(D), align_11(D));
  instance pointer: input_6(D)  Outer instance pointer: input_6(D) offset: 0 (bits) vtbl reference: 
Determining dynamic type for call: _16 = XXH32_finalize (h32_15, input_3, _2, align_11(D));
  Starting walk at: _16 = XXH32_finalize (h32_15, input_3, _2, align_11(D));
  instance pointer: input_3  Outer instance pointer: input_3 offset: 0 (bits) vtbl reference: 

IPA structures before propagation:

Jump functions:
  Jump functions of caller  __builtin_bswap64/56:
  Jump functions of caller  __builtin_bswap32/55:
  Jump functions of caller  memset/54:
  Jump functions of caller  memcpy/53:
  Jump functions of caller  free/52:
  Jump functions of caller  malloc/51:
  Jump functions of caller  __builtin_unreachable/50:
  Jump functions of caller  XXH64_hashFromCanonical/49:
    callsite  XXH64_hashFromCanonical/49 -> __builtin_bswap64/56 : 
       no arg info
  Jump functions of caller  XXH64_canonicalFromHash/48:
    callsite  XXH64_canonicalFromHash/48 -> __builtin_bswap64/56 : 
       no arg info
  Jump functions of caller  XXH64_digest/47:
    callsite  XXH64_digest/47 -> XXH64_finalize/39 : 
       param 0: UNKNOWN
         Unknown VR
       param 1: ANCESTOR: 0, offset 320, agg_preserved
[irange] const xxh_u8 * restrict [1, +INF]
       param 2: UNKNOWN
         Unknown VR
       param 3: CONST: 0
[irange] XXH_errorcode [0, 0]
    callsite  XXH64_digest/47 -> XXH64_mergeAccs/38 : 
       param 0: ANCESTOR: 0, offset 64, agg_preserved
[irange] const xxh_u8 * restrict [1, +INF]
  Jump functions of caller  XXH64_update/46:
    callsite  XXH64_update/46 -> memcpy/53 : 
       param 0: ANCESTOR: 0, offset 320
[irange] const xxh_u8 * restrict [1, +INF]
       param 1: UNKNOWN
         Unknown VR
       param 2: UNKNOWN
[irange] long unsigned int [1, 9223372036854775807] MASK 0x7fffffffffffffff VALUE 0x0
    callsite  XXH64_update/46 -> XXH64_consumeLong/37 : 
       param 0: ANCESTOR: 0, offset 64
[irange] const xxh_u8 * restrict [1, +INF]
       param 1: UNKNOWN
[irange] const xxh_u8 * restrict [1, +INF]
       param 2: UNKNOWN
[irange] size_t [32, 9223372036854775807] MASK 0x7fffffffffffffff VALUE 0x0
       param 3: CONST: 1
[irange] XXH_alignment [1, 1]
    callsite  XXH64_update/46 -> __builtin_unreachable/50 : 
       no arg info
    callsite  XXH64_update/46 -> XXH64_consumeLong/37 : 
       param 0: ANCESTOR: 0, offset 64
[irange] const xxh_u8 * restrict [1, +INF]
       param 1: ANCESTOR: 0, offset 320
[irange] const xxh_u8 * restrict [1, +INF]
       param 2: CONST: 32
[irange] size_t [32, 32]
       param 3: CONST: 0
[irange] XXH_errorcode [0, 0]
    callsite  XXH64_update/46 -> memcpy/53 : 
       param 0: UNKNOWN
[irange] const xxh_u8 * restrict [1, +INF]
       param 1: PASS THROUGH: 1, op nop_expr
[irange] const xxh_u8 * restrict [1, +INF]
       param 2: UNKNOWN
[irange] long unsigned int [0, 31] MASK 0x1f VALUE 0x0
    callsite  XXH64_update/46 -> memcpy/53 : 
       param 0: UNKNOWN
[irange] const xxh_u8 * restrict [1, +INF]
       param 1: PASS THROUGH: 1, op nop_expr
[irange] const xxh_u8 * restrict [1, +INF]
       param 2: PASS THROUGH: 2, op nop_expr
[irange] long unsigned int [0, 31] MASK 0x1f VALUE 0x0
    callsite  XXH64_update/46 -> __builtin_unreachable/50 : 
       no arg info
    callsite  XXH64_update/46 -> __builtin_unreachable/50 : 
       no arg info
  Jump functions of caller  XXH64_reset/45:
    callsite  XXH64_reset/45 -> memset/54 : 
       param 0: PASS THROUGH: 0, op nop_expr, agg_preserved
[irange] const xxh_u8 * restrict [1, +INF]
       param 1: CONST: 0
[irange] int [0, 0]
       param 2: CONST: 88
[irange] long unsigned int [88, 88]
    callsite  XXH64_reset/45 -> __builtin_unreachable/50 : 
       no arg info
  Jump functions of caller  XXH64_copyState/44:
    callsite  XXH64_copyState/44 -> memcpy/53 : 
       param 0: PASS THROUGH: 0, op nop_expr, agg_preserved
         Unknown VR
       param 1: PASS THROUGH: 1, op nop_expr, agg_preserved
         Unknown VR
       param 2: CONST: 88
[irange] long unsigned int [88, 88]
  Jump functions of caller  XXH64_freeState/43:
    callsite  XXH64_freeState/43 -> XXH32_freeState/22 : 
       param 0: PASS THROUGH: 0, op nop_expr, agg_preserved
         Unknown VR
  Jump functions of caller  XXH64_createState/42:
    callsite  XXH64_createState/42 -> malloc/51 : 
       param 0: CONST: 88
[irange] long unsigned int [88, 88]
  Jump functions of caller  XXH64/41:
    callsite  XXH64/41 -> XXH64_endian_align/40 : 
       param 0: PASS THROUGH: 0, op nop_expr, agg_preserved
         Unknown VR
       param 1: PASS THROUGH: 1, op nop_expr
         Unknown VR
       param 2: PASS THROUGH: 2, op nop_expr
         Unknown VR
       param 3: CONST: 1
[irange] XXH_alignment [1, 1]
  Jump functions of caller  XXH64_endian_align/40:
    callsite  XXH64_endian_align/40 -> XXH64_finalize/39 : 
       param 0: UNKNOWN
         Unknown VR
       param 1: UNKNOWN
         Unknown VR
       param 2: PASS THROUGH: 1, op nop_expr
         Unknown VR
       param 3: PASS THROUGH: 3, op nop_expr
         Unknown VR
    callsite  XXH64_endian_align/40 -> XXH64_mergeAccs/38 : 
       param 0: UNKNOWN
[irange] xxh_u64[4] * [1, +INF] MASK 0xfffffffffffffff8 VALUE 0x0
    callsite  XXH64_endian_align/40 -> XXH64_consumeLong/37 : 
       param 0: UNKNOWN
         Aggregate passed by reference:
           offset: 0, type: xxh_u64, PASS THROUGH: 2, op plus_expr 6983438078262162902
           offset: 64, type: xxh_u64, PASS THROUGH: 2, op plus_expr 14029467366897019727
           offset: 128, type: xxh_u64, PASS THROUGH: 2, op nop_expr
           offset: 192, type: xxh_u64, PASS THROUGH: 2, op plus_expr 7046029288634856825
[irange] xxh_u64[4] * [1, +INF] MASK 0xfffffffffffffff8 VALUE 0x0
       param 1: PASS THROUGH: 0, op nop_expr, agg_preserved
[irange] const xxh_u8 * restrict [1, +INF]
       param 2: PASS THROUGH: 1, op nop_expr
[irange] size_t [32, +INF]
       param 3: PASS THROUGH: 3, op nop_expr
         Unknown VR
    callsite  XXH64_endian_align/40 -> __builtin_unreachable/50 : 
       no arg info
  Jump functions of caller  XXH64_finalize/39:
    callsite  XXH64_finalize/39 -> __builtin_unreachable/50 : 
       no arg info
  Jump functions of caller  XXH64_mergeAccs/38:
    callsite  XXH64_mergeAccs/38 -> __builtin_unreachable/50 : 
       no arg info
  Jump functions of caller  XXH64_consumeLong/37:
    callsite  XXH64_consumeLong/37 -> __builtin_unreachable/50 : 
       no arg info
    callsite  XXH64_consumeLong/37 -> __builtin_unreachable/50 : 
       no arg info
    callsite  XXH64_consumeLong/37 -> __builtin_unreachable/50 : 
       no arg info
  Jump functions of caller  XXH32_hashFromCanonical/28:
    callsite  XXH32_hashFromCanonical/28 -> __builtin_bswap32/55 : 
       no arg info
  Jump functions of caller  XXH32_canonicalFromHash/27:
    callsite  XXH32_canonicalFromHash/27 -> __builtin_bswap32/55 : 
       no arg info
  Jump functions of caller  XXH32_digest/26:
    callsite  XXH32_digest/26 -> XXH32_finalize/18 : 
       param 0: UNKNOWN
         Unknown VR
       param 1: ANCESTOR: 0, offset 192, agg_preserved
[irange] const xxh_u8 * restrict [1, +INF]
       param 2: UNKNOWN
[irange] size_t [0, 4294967295] MASK 0xffffffff VALUE 0x0
       param 3: CONST: 0
[irange] XXH_errorcode [0, 0]
    callsite  XXH32_digest/26 -> XXH32_mergeAccs/17 : 
       param 0: ANCESTOR: 0, offset 64, agg_preserved
[irange] const xxh_u8 * restrict [1, +INF]
  Jump functions of caller  XXH32_update/25:
    callsite  XXH32_update/25 -> memcpy/53 : 
       param 0: ANCESTOR: 0, offset 192
[irange] const xxh_u8 * restrict [1, +INF]
       param 1: UNKNOWN
         Unknown VR
       param 2: UNKNOWN
[irange] long unsigned int [1, 9223372036854775807] MASK 0x7fffffffffffffff VALUE 0x0
    callsite  XXH32_update/25 -> XXH32_consumeLong/16 : 
       param 0: ANCESTOR: 0, offset 64
[irange] const xxh_u8 * restrict [1, +INF]
       param 1: UNKNOWN
[irange] const xxh_u8 * restrict [1, +INF]
       param 2: UNKNOWN
[irange] size_t [16, 9223372036854775807] MASK 0x7fffffffffffffff VALUE 0x0
       param 3: CONST: 1
[irange] XXH_alignment [1, 1]
    callsite  XXH32_update/25 -> __builtin_unreachable/50 : 
       no arg info
    callsite  XXH32_update/25 -> XXH32_consumeLong/16 : 
       param 0: ANCESTOR: 0, offset 64
[irange] const xxh_u8 * restrict [1, +INF]
       param 1: ANCESTOR: 0, offset 192
[irange] const xxh_u8 * restrict [1, +INF]
       param 2: CONST: 16
[irange] size_t [16, 16]
       param 3: CONST: 0
[irange] XXH_errorcode [0, 0]
    callsite  XXH32_update/25 -> memcpy/53 : 
       param 0: UNKNOWN
[irange] const xxh_u8 * restrict [1, +INF]
       param 1: PASS THROUGH: 1, op nop_expr
[irange] const xxh_u8 * restrict [1, +INF]
       param 2: UNKNOWN
[irange] long unsigned int [1, 15] MASK 0xf VALUE 0x0
    callsite  XXH32_update/25 -> memcpy/53 : 
       param 0: UNKNOWN
[irange] const xxh_u8 * restrict [1, +INF]
       param 1: PASS THROUGH: 1, op nop_expr
[irange] const xxh_u8 * restrict [1, +INF]
       param 2: PASS THROUGH: 2, op nop_expr
[irange] long unsigned int [0, 15] MASK 0xf VALUE 0x0
    callsite  XXH32_update/25 -> __builtin_unreachable/50 : 
       no arg info
    callsite  XXH32_update/25 -> __builtin_unreachable/50 : 
       no arg info
  Jump functions of caller  XXH32_reset/24:
    callsite  XXH32_reset/24 -> memset/54 : 
       param 0: PASS THROUGH: 0, op nop_expr, agg_preserved
[irange] const xxh_u8 * restrict [1, +INF]
       param 1: CONST: 0
[irange] int [0, 0]
       param 2: CONST: 48
[irange] long unsigned int [48, 48]
    callsite  XXH32_reset/24 -> __builtin_unreachable/50 : 
       no arg info
  Jump functions of caller  XXH32_copyState/23:
    callsite  XXH32_copyState/23 -> memcpy/53 : 
       param 0: PASS THROUGH: 0, op nop_expr, agg_preserved
         Unknown VR
       param 1: PASS THROUGH: 1, op nop_expr, agg_preserved
         Unknown VR
       param 2: CONST: 48
[irange] long unsigned int [48, 48]
  Jump functions of caller  XXH32_freeState/22:
    callsite  XXH32_freeState/22 -> free/52 : 
       param 0: PASS THROUGH: 0, op nop_expr, agg_preserved
         Unknown VR
  Jump functions of caller  XXH32_createState/21:
    callsite  XXH32_createState/21 -> malloc/51 : 
       param 0: CONST: 48
[irange] long unsigned int [48, 48]
  Jump functions of caller  XXH32/20:
    callsite  XXH32/20 -> XXH32_endian_align/19 : 
       param 0: PASS THROUGH: 0, op nop_expr, agg_preserved
         Unknown VR
       param 1: PASS THROUGH: 1, op nop_expr
         Unknown VR
       param 2: PASS THROUGH: 2, op nop_expr
         Unknown VR
       param 3: CONST: 1
[irange] XXH_alignment [1, 1]
  Jump functions of caller  XXH32_endian_align/19:
    callsite  XXH32_endian_align/19 -> XXH32_finalize/18 : 
       param 0: UNKNOWN
         Unknown VR
       param 1: UNKNOWN
         Unknown VR
       param 2: PASS THROUGH: 1, op bit_and_expr 15
[irange] long unsigned int [0, 15] MASK 0xf VALUE 0x0
       param 3: PASS THROUGH: 3, op nop_expr
         Unknown VR
    callsite  XXH32_endian_align/19 -> XXH32_consumeLong/16 : 
       param 0: UNKNOWN
         Aggregate passed by reference:
           offset: 0, type: xxh_u32, PASS THROUGH: 2, op plus_expr 606290984
           offset: 32, type: xxh_u32, PASS THROUGH: 2, op plus_expr 2246822519
           offset: 64, type: xxh_u32, PASS THROUGH: 2, op nop_expr
           offset: 96, type: xxh_u32, PASS THROUGH: 2, op plus_expr 1640531535
[irange] xxh_u32[4] * [1, +INF] MASK 0xfffffffffffffffc VALUE 0x0
       param 1: PASS THROUGH: 0, op nop_expr, agg_preserved
[irange] const xxh_u8 * restrict [1, +INF]
       param 2: PASS THROUGH: 1, op nop_expr
[irange] size_t [16, +INF]
       param 3: PASS THROUGH: 3, op nop_expr
         Unknown VR
    callsite  XXH32_endian_align/19 -> __builtin_unreachable/50 : 
       no arg info
  Jump functions of caller  XXH32_finalize/18:
    callsite  XXH32_finalize/18 -> __builtin_unreachable/50 : 
       no arg info
  Jump functions of caller  XXH32_mergeAccs/17:
    callsite  XXH32_mergeAccs/17 -> __builtin_unreachable/50 : 
       no arg info
  Jump functions of caller  XXH32_consumeLong/16:
    callsite  XXH32_consumeLong/16 -> __builtin_unreachable/50 : 
       no arg info
    callsite  XXH32_consumeLong/16 -> __builtin_unreachable/50 : 
       no arg info
    callsite  XXH32_consumeLong/16 -> __builtin_unreachable/50 : 
       no arg info
  Jump functions of caller  XXH_versionNumber/12:

 Propagating constants:

Not considering XXH64_hashFromCanonical/49 for cloning; -fipa-cp-clone disabled.
Not considering XXH64_canonicalFromHash/48 for cloning; -fipa-cp-clone disabled.
Not considering XXH64_digest/47 for cloning; -fipa-cp-clone disabled.
Not considering XXH64_update/46 for cloning; -fipa-cp-clone disabled.
Not considering XXH64_reset/45 for cloning; -fipa-cp-clone disabled.
Not considering XXH64_copyState/44 for cloning; -fipa-cp-clone disabled.
Not considering XXH64_freeState/43 for cloning; -fipa-cp-clone disabled.
Not considering XXH64/41 for cloning; -fipa-cp-clone disabled.
Not considering XXH32_hashFromCanonical/28 for cloning; -fipa-cp-clone disabled.
Not considering XXH32_canonicalFromHash/27 for cloning; -fipa-cp-clone disabled.
Not considering XXH32_digest/26 for cloning; -fipa-cp-clone disabled.
Not considering XXH32_update/25 for cloning; -fipa-cp-clone disabled.
Not considering XXH32_reset/24 for cloning; -fipa-cp-clone disabled.
Not considering XXH32_copyState/23 for cloning; -fipa-cp-clone disabled.
Not considering XXH32_freeState/22 for cloning; -fipa-cp-clone disabled.
Not considering XXH32/20 for cloning; -fipa-cp-clone disabled.

overall_size: 603
 - context independent values, size: 32, time_benefit: 1.000000
     Decided to specialize for all known contexts, code not going to grow.
 - context independent values, size: 41, time_benefit: 1.000000
     Decided to specialize for all known contexts, code not going to grow.

IPA lattices after all propagation:

Lattices:
  Node: XXH64_hashFromCanonical/49:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH64_canonicalFromHash/48:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [1]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH64_digest/47:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH64_update/46:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [1]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [2]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH64_reset/45:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [1]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH64_copyState/44:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [1]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH64_freeState/43:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH64_createState/42:
  Node: XXH64/41:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [1]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [2]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH64_endian_align/40:
    param [0]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [1]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [2]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [3]:     nothing known [loc_time: 0, loc_size: 0, prop_time: 25.031, prop_size: 89]
         ctxs: VARIABLE
         Bits: value = 0x1, mask = 0x0
         [irange] XXH_alignment [1, 1]
        AGGS VARIABLE
  Node: XXH64_finalize/39:
    param [0]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [1]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [2]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [3]:     nothing known [loc_time: 8, loc_size: 47, prop_time: 8, prop_size: 47]
                   nothing known [loc_time: 8, loc_size: 47, prop_time: 8, prop_size: 47]
         ctxs: VARIABLE
         Bits: value = 0x0, mask = 0x1
         [irange] XXH_alignment [0, 1]
        AGGS VARIABLE
  Node: XXH64_mergeAccs/38:
    param [0]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [irange] const xxh_u64 * [1, +INF]
        AGGS BOTTOM
  Node: XXH64_consumeLong/37:
    param [0]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [irange] xxh_u64 * restrict [1, +INF]
        AGGS VARIABLE
        ref offset 0: VARIABLE
        ref offset 64: VARIABLE
        ref offset 128: VARIABLE
        ref offset 192: VARIABLE
    param [1]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [2]: VARIABLE
                   nothing known [loc_time: 4, loc_size: 51, prop_time: 4, prop_size: 51]
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [3]:     nothing known [loc_time: 73.7273, loc_size: 42, prop_time: 73.7273, prop_size: 42]
                   nothing known [loc_time: 73.7273, loc_size: 42, prop_time: 73.7273, prop_size: 42]
         ctxs: VARIABLE
         Bits: value = 0x0, mask = 0x1
         [irange] XXH_alignment [0, 1]
        AGGS VARIABLE
  Node: XXH32_hashFromCanonical/28:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH32_canonicalFromHash/27:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [1]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH32_digest/26:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH32_update/25:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [1]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [2]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH32_reset/24:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [1]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH32_copyState/23:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [1]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH32_freeState/22:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH32_createState/21:
  Node: XXH32/20:
    param [0]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [1]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [2]: BOTTOM
         ctxs: BOTTOM
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
  Node: XXH32_endian_align/19:
    param [0]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [1]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [2]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [3]:     nothing known [loc_time: 0, loc_size: 0, prop_time: 24.031, prop_size: 76]
         ctxs: VARIABLE
         Bits: value = 0x1, mask = 0x0
         [irange] XXH_alignment [1, 1]
        AGGS VARIABLE
  Node: XXH32_finalize/18:
    param [0]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [1]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS BOTTOM
    param [2]: VARIABLE
         ctxs: VARIABLE
         Bits: value = 0x0, mask = 0xffffffff
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [3]:     nothing known [loc_time: 7, loc_size: 34, prop_time: 7, prop_size: 34]
                   nothing known [loc_time: 7, loc_size: 34, prop_time: 7, prop_size: 34]
         ctxs: VARIABLE
         Bits: value = 0x0, mask = 0x1
         [irange] XXH_alignment [0, 1]
        AGGS VARIABLE
  Node: XXH32_mergeAccs/17:
    param [0]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [irange] const xxh_u32 * [1, +INF]
        AGGS BOTTOM
  Node: XXH32_consumeLong/16:
    param [0]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [irange] xxh_u32 * restrict [1, +INF]
        AGGS VARIABLE
        ref offset 0: VARIABLE
        ref offset 32: VARIABLE
        ref offset 64: VARIABLE
        ref offset 96: VARIABLE
    param [1]: VARIABLE
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [2]: VARIABLE
                   nothing known [loc_time: 4, loc_size: 51, prop_time: 4, prop_size: 51]
         ctxs: VARIABLE
         Bits unusable (BOTTOM)
         [unsupported_range] VARYING
        AGGS VARIABLE
    param [3]:     nothing known [loc_time: 73.7273, loc_size: 42, prop_time: 73.7273, prop_size: 42]
                   nothing known [loc_time: 73.7273, loc_size: 42, prop_time: 73.7273, prop_size: 42]
         ctxs: VARIABLE
         Bits: value = 0x0, mask = 0x1
         [irange] XXH_alignment [0, 1]
        AGGS VARIABLE
  Node: XXH_versionNumber/12:

IPA decision stage:

 - Creating a specialized node of XXH64_endian_align/40 for all known contexts.
    replacing param #3 align with const 1
 - Creating a specialized node of XXH32_endian_align/19 for all known contexts.
    replacing param #3 align with const 1
Propagated bits info for function XXH32_endian_align.constprop/94:
 param 3: value = 0x1, mask = 0x0
Propagated bits info for function XXH64_endian_align.constprop/93:
 param 3: value = 0x1, mask = 0x0
Propagated bits info for function XXH64_endian_align/40:
 param 3: value = 0x1, mask = 0x0
Propagated bits info for function XXH64_finalize/39:
 param 3: value = 0x0, mask = 0x1
Propagated bits info for function XXH64_consumeLong/37:
 param 3: value = 0x0, mask = 0x1
Propagated bits info for function XXH32_endian_align/19:
 param 3: value = 0x1, mask = 0x0
Propagated bits info for function XXH32_finalize/18:
 param 2: value = 0x0, mask = 0xffffffff
 param 3: value = 0x0, mask = 0x1
Propagated bits info for function XXH32_consumeLong/16:
 param 3: value = 0x0, mask = 0x1

IPA constant propagation end

Reclaiming functions: XXH64_endian_align/40 XXH32_endian_align/19
Reclaiming variables:
Clearing address taken flags:
Symbol table:

XXH32_endian_align.constprop.0/94 (XXH32_endian_align.constprop)
  Type: function definition analyzed
  Visibility:
  References: 
  Referring: 
  Clone of XXH32_endian_align/19
  Availability: local
  Function flags: count:1073741824 (estimated locally) local
  Called by: XXH32/20 (1073741824 (estimated locally),1.00 per call) 
  Calls: __builtin_unreachable/50 (0 (precise),0.00 per call) XXH32_consumeLong/16 (248034361 (estimated locally),0.23 per call) XXH32_finalize/18 (1073741824 (estimated locally),1.00 per call) 
XXH64_endian_align.constprop.0/93 (XXH64_endian_align.constprop)
  Type: function definition analyzed
  Visibility:
  References: 
  Referring: 
  Clone of XXH64_endian_align/40
  Availability: local
  Function flags: count:1073741824 (estimated locally) local
  Called by: XXH64/41 (1073741824 (estimated locally),1.00 per call) 
  Calls: __builtin_unreachable/50 (0 (precise),0.00 per call) XXH64_consumeLong/37 (248034361 (estimated locally),0.23 per call) XXH64_mergeAccs/38 (248034361 (estimated locally),0.23 per call) XXH64_finalize/39 (1073741824 (estimated locally),1.00 per call) 
__builtin_bswap64/56 (__builtin_bswap64)
  Type: function
  Visibility: semantic_interposition external public
  References: 
  Referring: 
  Availability: not_available
  Function flags:
  Called by: XXH64_hashFromCanonical/49 (1073741824 (estimated locally),1.00 per call) XXH64_canonicalFromHash/48 (1073741824 (estimated locally),1.00 per call) 
  Calls: 
__builtin_bswap32/55 (__builtin_bswap32)
  Type: function
  Visibility: semantic_interposition external public
  References: 
  Referring: 
  Availability: not_available
  Function flags:
  Called by: XXH32_hashFromCanonical/28 (1073741824 (estimated locally),1.00 per call) XXH32_canonicalFromHash/27 (1073741824 (estimated locally),1.00 per call) 
  Calls: 
memset/54 (memset)
  Type: function
  Visibility: semantic_interposition external public
  References: 
  Referring: 
  Availability: not_available
  Function flags:
  Called by: XXH64_reset/45 (1073741824 (estimated locally),1.00 per call) XXH32_reset/24 (1073741824 (estimated locally),1.00 per call) 
  Calls: 
memcpy/53 (memcpy)
  Type: function
  Visibility: semantic_interposition external public
  References: 
  Referring: 
  Availability: not_available
  Function flags:
  Called by: XXH64_update/46 (231491942 (estimated locally),0.22 per call) XXH64_update/46 (231491942 (estimated locally),0.22 per call) XXH64_update/46 (178011189 (estimated locally),0.17 per call) XXH64_copyState/44 (1073741824 (estimated locally),1.00 per call) XXH32_update/25 (231491942 (estimated locally),0.22 per call) XXH32_update/25 (231491942 (estimated locally),0.22 per call) XXH32_update/25 (178011189 (estimated locally),0.17 per call) XXH32_copyState/23 (1073741824 (estimated locally),1.00 per call) 
  Calls: 
free/52 (free)
  Type: function
  Visibility: semantic_interposition external public
  References: 
  Referring: 
  Availability: not_available
  Function flags:
  Called by: XXH32_freeState/22 (1073741824 (estimated locally),1.00 per call) 
  Calls: 
malloc/51 (malloc)
  Type: function
  Visibility: semantic_interposition external public
  References: 
  Referring: 
  Availability: not_available
  Function flags: decl_is_malloc
  Called by: XXH64_createState/42 (1073741824 (estimated locally),1.00 per call) XXH32_createState/21 (1073741824 (estimated locally),1.00 per call) 
  Calls: 
__builtin_unreachable/50 (__builtin_unreachable)
  Type: function
  Visibility: semantic_interposition external public
  References: 
  Referring: 
  Availability: not_available
  Function flags:
  Called by: XXH32_endian_align.constprop.0/94 (0 (precise),0.00 per call) XXH64_endian_align.constprop.0/93 (0 (precise),0.00 per call) XXH64_update/46 (0 (precise),0.00 per call) XXH64_update/46 (0 (precise),0.00 per call) XXH64_update/46 (0 (precise),0.00 per call) XXH64_reset/45 (0 (precise),0.00 per call) XXH32_update/25 (0 (precise),0.00 per call) XXH32_update/25 (0 (precise),0.00 per call) XXH32_update/25 (0 (precise),0.00 per call) XXH32_reset/24 (0 (precise),0.00 per call) XXH64_finalize/39 (0 (precise),0.00 per call) XXH64_mergeAccs/38 (0 (precise),0.00 per call) XXH64_consumeLong/37 (0 (precise),0.00 per call) XXH64_consumeLong/37 (0 (precise),0.00 per call) XXH64_consumeLong/37 (0 (precise),0.00 per call) XXH32_finalize/18 (0 (precise),0.00 per call) XXH32_mergeAccs/17 (0 (precise),0.00 per call) XXH32_consumeLong/16 (0 (precise),0.00 per call) XXH32_consumeLong/16 (0 (precise),0.00 per call) XXH32_consumeLong/16 (0 (precise),0.00 per call) 
  Calls: 
XXH64_hashFromCanonical/49 (XXH64_hashFromCanonical)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: __builtin_bswap64/56 (1073741824 (estimated locally),1.00 per call) 
XXH64_canonicalFromHash/48 (XXH64_canonicalFromHash)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: __builtin_bswap64/56 (1073741824 (estimated locally),1.00 per call) 
XXH64_digest/47 (XXH64_digest)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: XXH64_finalize/39 (1073741824 (estimated locally),1.00 per call) XXH64_mergeAccs/38 (536870912 (estimated locally),0.50 per call) 
XXH64_update/46 (XXH64_update)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741822 (estimated locally) body
  Called by: 
  Calls: memcpy/53 (231491942 (estimated locally),0.22 per call) XXH64_consumeLong/37 (231491942 (estimated locally),0.22 per call) __builtin_unreachable/50 (0 (precise),0.00 per call) XXH64_consumeLong/37 (231491942 (estimated locally),0.22 per call) memcpy/53 (231491942 (estimated locally),0.22 per call) memcpy/53 (178011189 (estimated locally),0.17 per call) __builtin_unreachable/50 (0 (precise),0.00 per call) __builtin_unreachable/50 (0 (precise),0.00 per call) 
XXH64_reset/45 (XXH64_reset)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: memset/54 (1073741824 (estimated locally),1.00 per call) __builtin_unreachable/50 (0 (precise),0.00 per call) 
XXH64_copyState/44 (XXH64_copyState)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: memcpy/53 (1073741824 (estimated locally),1.00 per call) 
XXH64_freeState/43 (XXH64_freeState)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body icf_merged
  Called by: 
  Calls: XXH32_freeState/22 (1073741824 (estimated locally),1.00 per call) 
XXH64_createState/42 (XXH64_createState)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body decl_is_malloc
  Called by: 
  Calls: malloc/51 (1073741824 (estimated locally),1.00 per call) 
XXH64/41 (XXH64)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: XXH64_endian_align.constprop.0/93 (1073741824 (estimated locally),1.00 per call) 
XXH64_endian_align/40 (XXH64_endian_align)
  Type: function
  Body removed by symtab_remove_unreachable_nodes
  Visibility: semantic_interposition prevailing_def_ironly
  References: 
  Referring: 
  Availability: not_available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: 
XXH64_finalize/39 (XXH64_finalize)
  Type: function definition analyzed
  Visibility: semantic_interposition prevailing_def_ironly
  References: 
  Referring: 
  Availability: local
  Function flags: count:268435456 (estimated locally) body local
  Called by: XXH64_endian_align.constprop.0/93 (1073741824 (estimated locally),1.00 per call) XXH64_digest/47 (1073741824 (estimated locally),1.00 per call) 
  Calls: __builtin_unreachable/50 (0 (precise),0.00 per call) 
XXH64_mergeAccs/38 (XXH64_mergeAccs)
  Type: function definition analyzed
  Visibility: semantic_interposition prevailing_def_ironly
  References: 
  Referring: 
  Availability: local
  Function flags: count:1073741824 (estimated locally) body local
  Called by: XXH64_endian_align.constprop.0/93 (248034361 (estimated locally),0.23 per call) XXH64_digest/47 (536870912 (estimated locally),0.50 per call) 
  Calls: __builtin_unreachable/50 (0 (precise),0.00 per call) 
XXH64_consumeLong/37 (XXH64_consumeLong)
  Type: function definition analyzed
  Visibility: semantic_interposition prevailing_def_ironly
  References: 
  Referring: 
  Availability: local
  Function flags: count:118111600 (estimated locally) body local
  Called by: XXH64_endian_align.constprop.0/93 (248034361 (estimated locally),0.23 per call) XXH64_update/46 (231491942 (estimated locally),0.22 per call) XXH64_update/46 (231491942 (estimated locally),0.22 per call) 
  Calls: __builtin_unreachable/50 (0 (precise),0.00 per call) __builtin_unreachable/50 (0 (precise),0.00 per call) __builtin_unreachable/50 (0 (precise),0.00 per call) 
XXH32_hashFromCanonical/28 (XXH32_hashFromCanonical)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: __builtin_bswap32/55 (1073741824 (estimated locally),1.00 per call) 
XXH32_canonicalFromHash/27 (XXH32_canonicalFromHash)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: __builtin_bswap32/55 (1073741824 (estimated locally),1.00 per call) 
XXH32_digest/26 (XXH32_digest)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: XXH32_finalize/18 (1073741824 (estimated locally),1.00 per call) XXH32_mergeAccs/17 (536870912 (estimated locally),0.50 per call) 
XXH32_update/25 (XXH32_update)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741822 (estimated locally) body
  Called by: 
  Calls: memcpy/53 (231491942 (estimated locally),0.22 per call) XXH32_consumeLong/16 (231491942 (estimated locally),0.22 per call) __builtin_unreachable/50 (0 (precise),0.00 per call) XXH32_consumeLong/16 (231491942 (estimated locally),0.22 per call) memcpy/53 (231491942 (estimated locally),0.22 per call) memcpy/53 (178011189 (estimated locally),0.17 per call) __builtin_unreachable/50 (0 (precise),0.00 per call) __builtin_unreachable/50 (0 (precise),0.00 per call) 
XXH32_reset/24 (XXH32_reset)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: memset/54 (1073741824 (estimated locally),1.00 per call) __builtin_unreachable/50 (0 (precise),0.00 per call) 
XXH32_copyState/23 (XXH32_copyState)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: memcpy/53 (1073741824 (estimated locally),1.00 per call) 
XXH32_freeState/22 (XXH32_freeState)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body icf_merged
  Called by: XXH64_freeState/43 (1073741824 (estimated locally),1.00 per call) 
  Calls: free/52 (1073741824 (estimated locally),1.00 per call) 
XXH32_createState/21 (XXH32_createState)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body decl_is_malloc
  Called by: 
  Calls: malloc/51 (1073741824 (estimated locally),1.00 per call) 
XXH32/20 (XXH32)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: XXH32_endian_align.constprop.0/94 (1073741824 (estimated locally),1.00 per call) 
XXH32_endian_align/19 (XXH32_endian_align)
  Type: function
  Body removed by symtab_remove_unreachable_nodes
  Visibility: semantic_interposition prevailing_def_ironly
  References: 
  Referring: 
  Availability: not_available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: 
XXH32_finalize/18 (XXH32_finalize)
  Type: function definition analyzed
  Visibility: semantic_interposition prevailing_def_ironly
  References: 
  Referring: 
  Availability: local
  Function flags: count:268435456 (estimated locally) body local
  Called by: XXH32_endian_align.constprop.0/94 (1073741824 (estimated locally),1.00 per call) XXH32_digest/26 (1073741824 (estimated locally),1.00 per call) 
  Calls: __builtin_unreachable/50 (0 (precise),0.00 per call) 
XXH32_mergeAccs/17 (XXH32_mergeAccs)
  Type: function definition analyzed
  Visibility: semantic_interposition prevailing_def_ironly
  References: 
  Referring: 
  Availability: local
  Function flags: count:1073741824 (estimated locally) body local
  Called by: XXH32_digest/26 (536870912 (estimated locally),0.50 per call) 
  Calls: __builtin_unreachable/50 (0 (precise),0.00 per call) 
XXH32_consumeLong/16 (XXH32_consumeLong)
  Type: function definition analyzed
  Visibility: semantic_interposition prevailing_def_ironly
  References: 
  Referring: 
  Availability: local
  Function flags: count:118111600 (estimated locally) body local
  Called by: XXH32_endian_align.constprop.0/94 (248034361 (estimated locally),0.23 per call) XXH32_update/25 (231491942 (estimated locally),0.22 per call) XXH32_update/25 (231491942 (estimated locally),0.22 per call) 
  Calls: __builtin_unreachable/50 (0 (precise),0.00 per call) __builtin_unreachable/50 (0 (precise),0.00 per call) __builtin_unreachable/50 (0 (precise),0.00 per call) 
XXH_versionNumber/12 (XXH_versionNumber)
  Type: function definition analyzed
  Visibility: externally_visible semantic_interposition public
  References: 
  Referring: 
  Availability: available
  Function flags: count:1073741824 (estimated locally) body
  Called by: 
  Calls: 

;; Function XXH32_consumeLong (XXH32_consumeLong, funcdef_no=16, decl_uid=2634, cgraph_uid=17, symbol_order=16)

Modification phase of node XXH32_consumeLong/16
Setting value range of param 0 (now 0) [irange] xxh_u32 * restrict [1, +INF]]
Setting value range of param 3 (now 3) [irange] XXH_alignment [0, 1] MASK 0x1 VALUE 0x0]
Adjusting mask for param 3 to 0x1
__attribute__((returns_nonnull, unused))
const xxh_u8 * XXH32_consumeLong (xxh_u32 * restrict acc, const xxh_u8 * restrict input, size_t len, XXH_alignment align)
{
  xxh_u32 acc;
  xxh_u32 acc;
  xxh_u32 acc;
  xxh_u32 acc;
  const xxh_u8 * const limit;
  unsigned int _1;
  unsigned int _2;
  unsigned int _3;
  unsigned int _4;
  unsigned int _13;
  unsigned int _14;
  unsigned int _16;
  unsigned int _17;
  unsigned int _23;
  unsigned int _29;
  unsigned int _30;
  unsigned int _31;
  unsigned int _32;
  unsigned int _36;
  unsigned int _37;
  unsigned int _38;
  unsigned int _39;
  unsigned int _43;
  unsigned int _44;
  unsigned int _45;
  long unsigned int _46;

  <bb 2> [local count: 118111600]:
  _46 = len_8(D) + 18446744073709551601;
  limit_9 = input_7(D) + _46;
  if (acc_10(D) == 0B)
    goto <bb 3>; [0.00%]
  else
    goto <bb 4>; [100.00%]

  <bb 3> [count: 0]:
  __builtin_unreachable ();

  <bb 4> [local count: 118111600]:
  if (input_7(D) == 0B)
    goto <bb 5>; [0.00%]
  else
    goto <bb 6>; [100.00%]

  <bb 5> [count: 0]:
  __builtin_unreachable ();

  <bb 6> [local count: 118111600]:
  if (len_8(D) <= 15)
    goto <bb 7>; [0.00%]
  else
    goto <bb 22>; [100.00%]

  <bb 7> [count: 0]:
  __builtin_unreachable ();

  <bb 22> [local count: 118111600]:

  <bb 8> [local count: 1073741824]:
  # input_5 = PHI <input_7(D)(22), input_25(23)>
  if (align_12(D) == 1)
    goto <bb 9>; [34.00%]
  else
    goto <bb 10>; [66.00%]

  <bb 9> [local count: 365072224]:
  _43 = MEM[(const xxh_unalign32 *)input_5];
  goto <bb 11>; [100.00%]

  <bb 10> [local count: 708669600]:
  _44 = MEM[(const xxh_u32 *)input_5];

  <bb 11> [local count: 1073741824]:
  # _45 = PHI <_43(9), _44(10)>
  _1 = *acc_10(D);
  _39 = _45 * 2246822519;
  acc_40 = _1 + _39;
  acc_41 = acc_40 r>> 19;
  acc_42 = acc_41 * 2654435761;
  *acc_10(D) = acc_42;
  if (align_12(D) == 1)
    goto <bb 12>; [34.00%]
  else
    goto <bb 13>; [66.00%]

  <bb 12> [local count: 365072224]:
  _36 = MEM[(const xxh_unalign32 *)input_5 + 4B];
  goto <bb 14>; [100.00%]

  <bb 13> [local count: 708669600]:
  _37 = MEM[(const xxh_u32 *)input_5 + 4B];

  <bb 14> [local count: 1073741824]:
  # _38 = PHI <_36(12), _37(13)>
  _2 = MEM[(xxh_u32 *)acc_10(D) + 4B];
  _32 = _38 * 2246822519;
  acc_33 = _2 + _32;
  acc_34 = acc_33 r>> 19;
  acc_35 = acc_34 * 2654435761;
  MEM[(xxh_u32 *)acc_10(D) + 4B] = acc_35;
  if (align_12(D) == 1)
    goto <bb 15>; [34.00%]
  else
    goto <bb 16>; [66.00%]

  <bb 15> [local count: 365072224]:
  _29 = MEM[(const xxh_unalign32 *)input_5 + 8B];
  goto <bb 17>; [100.00%]

  <bb 16> [local count: 708669600]:
  _30 = MEM[(const xxh_u32 *)input_5 + 8B];

  <bb 17> [local count: 1073741824]:
  # _31 = PHI <_29(15), _30(16)>
  _3 = MEM[(xxh_u32 *)acc_10(D) + 8B];
  _13 = _31 * 2246822519;
  acc_26 = _3 + _13;
  acc_27 = acc_26 r>> 19;
  acc_28 = acc_27 * 2654435761;
  MEM[(xxh_u32 *)acc_10(D) + 8B] = acc_28;
  if (align_12(D) == 1)
    goto <bb 18>; [34.00%]
  else
    goto <bb 19>; [66.00%]

  <bb 18> [local count: 365072224]:
  _17 = MEM[(const xxh_unalign32 *)input_5 + 12B];
  goto <bb 20>; [100.00%]

  <bb 19> [local count: 708669600]:
  _16 = MEM[(const xxh_u32 *)input_5 + 12B];

  <bb 20> [local count: 1073741824]:
  # _14 = PHI <_17(18), _16(19)>
  _4 = MEM[(xxh_u32 *)acc_10(D) + 12B];
  _23 = _14 * 2246822519;
  acc_22 = _4 + _23;
  acc_20 = acc_22 r>> 19;
  acc_19 = acc_20 * 2654435761;
  MEM[(xxh_u32 *)acc_10(D) + 12B] = acc_19;
  input_25 = input_5 + 16;
  if (limit_9 > input_25)
    goto <bb 23>; [89.00%]
  else
    goto <bb 21>; [11.00%]

  <bb 23> [local count: 955630224]:
  goto <bb 8>; [100.00%]

  <bb 21> [local count: 118111600]:
  return input_25;

}



;; Function XXH32_finalize (XXH32_finalize, funcdef_no=18, decl_uid=2648, cgraph_uid=19, symbol_order=18)

Modification phase of node XXH32_finalize/18
Setting value range of param 2 (now 2) [irange] size_t [0, +INF] MASK 0xffffffff VALUE 0x0]
Adjusting mask for param 2 to 0xffffffff
Setting value range of param 3 (now 3) [irange] XXH_alignment [0, 1] MASK 0x1 VALUE 0x0]
Adjusting mask for param 3 to 0x1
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

  <bb 2> [local count: 268435456]:
  if (ptr_33(D) == 0B)
    goto <bb 3>; [30.00%]
  else
    goto <bb 5>; [70.00%]

  <bb 3> [local count: 80530636]:
  if (len_27(D) != 0)
    goto <bb 4>; [0.00%]
  else
    goto <bb 5>; [100.00%]

  <bb 4> [count: 0]:
  __builtin_unreachable ();

  <bb 5> [local count: 268435456]:
  len_28 = len_27(D) & 15;
  goto <bb 10>; [100.00%]

  <bb 6> [local count: 805306368]:
  if (align_13(D) == 1)
    goto <bb 7>; [34.00%]
  else
    goto <bb 8>; [66.00%]

  <bb 7> [local count: 273804168]:
  _26 = MEM[(const xxh_unalign32 *)ptr_36];
  goto <bb 9>; [100.00%]

  <bb 8> [local count: 531502200]:
  _14 = MEM[(const xxh_u32 *)ptr_36];

  <bb 9> [local count: 805306368]:
  # _20 = PHI <_26(7), _14(8)>
  _15 = _20 * 3266489917;
  hash_16 = _15 + hash_34;
  ptr_17 = ptr_36 + 4;
  _1 = hash_16 r>> 15;
  hash_18 = _1 * 668265263;
  len_19 = len_31 + 18446744073709551612;

  <bb 10> [local count: 1073741824]:
  # hash_34 = PHI <hash_29(D)(5), hash_18(9)>
  # ptr_36 = PHI <ptr_33(D)(5), ptr_17(9)>
  # len_31 = PHI <len_28(5), len_19(9)>
  if (len_31 > 3)
    goto <bb 6>; [75.00%]
  else
    goto <bb 14>; [25.00%]

  <bb 14> [local count: 268435456]:
  goto <bb 12>; [100.00%]

  <bb 11> [local count: 805306368]:
  ptr_24 = ptr_37 + 1;
  _2 = *ptr_37;
  _3 = (unsigned int) _2;
  _25 = _3 * 374761393;
  hash_22 = _25 + hash_35;
  _4 = hash_22 r>> 21;
  hash_23 = _4 * 2654435761;
  len_12 = len_32 + 18446744073709551615;

  <bb 12> [local count: 1073741824]:
  # hash_35 = PHI <hash_34(14), hash_23(11)>
  # ptr_37 = PHI <ptr_36(14), ptr_24(11)>
  # len_32 = PHI <len_31(14), len_12(11)>
  if (len_32 != 0)
    goto <bb 11>; [75.00%]
  else
    goto <bb 13>; [25.00%]

  <bb 13> [local count: 268435456]:
  _21 = hash_35 >> 15;
  hash_10 = _21 ^ hash_35;
  hash_11 = hash_10 * 2246822519;
  _8 = hash_11 >> 13;
  hash_9 = _8 ^ hash_11;
  hash_5 = hash_9 * 3266489917;
  _6 = hash_5 >> 16;
  hash_7 = hash_5 ^ _6;
  return hash_7;

}



;; Function XXH64_consumeLong (XXH64_consumeLong, funcdef_no=37, decl_uid=2794, cgraph_uid=38, symbol_order=37)

Modification phase of node XXH64_consumeLong/37
Setting value range of param 0 (now 0) [irange] xxh_u64 * restrict [1, +INF]]
Setting value range of param 3 (now 3) [irange] XXH_alignment [0, 1] MASK 0x1 VALUE 0x0]
Adjusting mask for param 3 to 0x1
__attribute__((returns_nonnull, unused))
const xxh_u8 * XXH64_consumeLong (xxh_u64 * restrict acc, const xxh_u8 * restrict input, size_t len, XXH_alignment align)
{
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 acc;
  xxh_u64 acc;
  const xxh_u8 * const limit;
  long unsigned int _7;
  long unsigned int _8;
  long unsigned int _9;
  long unsigned int _10;
  long long unsigned int _13;
  long unsigned int _14;
  long unsigned int _16;
  long unsigned int _17;
  long long unsigned int _23;
  long unsigned int _29;
  long unsigned int _30;
  long unsigned int _31;
  long long unsigned int _32;
  long unsigned int _36;
  long unsigned int _37;
  long unsigned int _38;
  long long unsigned int _39;
  long unsigned int _43;
  long unsigned int _44;
  long unsigned int _45;
  long unsigned int _46;

  <bb 2> [local count: 118111600]:
  _46 = len_4(D) + 18446744073709551585;
  limit_5 = input_3(D) + _46;
  if (acc_6(D) == 0B)
    goto <bb 3>; [0.00%]
  else
    goto <bb 4>; [100.00%]

  <bb 3> [count: 0]:
  __builtin_unreachable ();

  <bb 4> [local count: 118111600]:
  if (input_3(D) == 0B)
    goto <bb 5>; [0.00%]
  else
    goto <bb 6>; [100.00%]

  <bb 5> [count: 0]:
  __builtin_unreachable ();

  <bb 6> [local count: 118111600]:
  if (len_4(D) <= 31)
    goto <bb 7>; [0.00%]
  else
    goto <bb 22>; [100.00%]

  <bb 7> [count: 0]:
  __builtin_unreachable ();

  <bb 22> [local count: 118111600]:

  <bb 8> [local count: 1073741824]:
  # input_1 = PHI <input_25(23), input_3(D)(22)>
  if (align_12(D) == 1)
    goto <bb 9>; [34.00%]
  else
    goto <bb 10>; [66.00%]

  <bb 9> [local count: 365072224]:
  _43 = MEM[(const xxh_unalign64 *)input_1];
  goto <bb 11>; [100.00%]

  <bb 10> [local count: 708669600]:
  _44 = MEM[(const xxh_u64 *)input_1];

  <bb 11> [local count: 1073741824]:
  # _45 = PHI <_43(9), _44(10)>
  _7 = *acc_6(D);
  _39 = _45 * 14029467366897019727;
  acc_40 = _7 + _39;
  acc_41 = acc_40 r>> 33;
  acc_42 = acc_41 * 11400714785074694791;
  *acc_6(D) = acc_42;
  if (align_12(D) == 1)
    goto <bb 12>; [34.00%]
  else
    goto <bb 13>; [66.00%]

  <bb 12> [local count: 365072224]:
  _36 = MEM[(const xxh_unalign64 *)input_1 + 8B];
  goto <bb 14>; [100.00%]

  <bb 13> [local count: 708669600]:
  _37 = MEM[(const xxh_u64 *)input_1 + 8B];

  <bb 14> [local count: 1073741824]:
  # _38 = PHI <_36(12), _37(13)>
  _8 = MEM[(xxh_u64 *)acc_6(D) + 8B];
  _32 = _38 * 14029467366897019727;
  acc_33 = _8 + _32;
  acc_34 = acc_33 r>> 33;
  acc_35 = acc_34 * 11400714785074694791;
  MEM[(xxh_u64 *)acc_6(D) + 8B] = acc_35;
  if (align_12(D) == 1)
    goto <bb 15>; [34.00%]
  else
    goto <bb 16>; [66.00%]

  <bb 15> [local count: 365072224]:
  _29 = MEM[(const xxh_unalign64 *)input_1 + 16B];
  goto <bb 17>; [100.00%]

  <bb 16> [local count: 708669600]:
  _30 = MEM[(const xxh_u64 *)input_1 + 16B];

  <bb 17> [local count: 1073741824]:
  # _31 = PHI <_29(15), _30(16)>
  _9 = MEM[(xxh_u64 *)acc_6(D) + 16B];
  _13 = _31 * 14029467366897019727;
  acc_26 = _9 + _13;
  acc_27 = acc_26 r>> 33;
  acc_28 = acc_27 * 11400714785074694791;
  MEM[(xxh_u64 *)acc_6(D) + 16B] = acc_28;
  if (align_12(D) == 1)
    goto <bb 18>; [34.00%]
  else
    goto <bb 19>; [66.00%]

  <bb 18> [local count: 365072224]:
  _17 = MEM[(const xxh_unalign64 *)input_1 + 24B];
  goto <bb 20>; [100.00%]

  <bb 19> [local count: 708669600]:
  _16 = MEM[(const xxh_u64 *)input_1 + 24B];

  <bb 20> [local count: 1073741824]:
  # _14 = PHI <_17(18), _16(19)>
  _10 = MEM[(xxh_u64 *)acc_6(D) + 24B];
  _23 = _14 * 14029467366897019727;
  acc_22 = _10 + _23;
  acc_20 = acc_22 r>> 33;
  acc_19 = acc_20 * 11400714785074694791;
  MEM[(xxh_u64 *)acc_6(D) + 24B] = acc_19;
  input_25 = input_1 + 32;
  if (limit_5 > input_25)
    goto <bb 23>; [89.00%]
  else
    goto <bb 21>; [11.00%]

  <bb 23> [local count: 955630224]:
  goto <bb 8>; [100.00%]

  <bb 21> [local count: 118111600]:
  return input_25;

}



;; Function XXH64_mergeAccs (XXH64_mergeAccs, funcdef_no=38, decl_uid=2807, cgraph_uid=39, symbol_order=38)

Modification phase of node XXH64_mergeAccs/38
Setting value range of param 0 (now 0) [irange] const xxh_u64 * [1, +INF]]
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
  if (acc_11(D) == 0B)
    goto <bb 3>; [0.00%]
  else
    goto <bb 4>; [100.00%]

  <bb 3> [count: 0]:
  __builtin_unreachable ();

  <bb 4> [local count: 1073741824]:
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

Modification phase of node XXH64_finalize/39
Setting value range of param 3 (now 3) [irange] XXH_alignment [0, 1] MASK 0x1 VALUE 0x0]
Adjusting mask for param 3 to 0x1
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

  <bb 2> [local count: 268435456]:
  if (ptr_15(D) == 0B)
    goto <bb 3>; [30.00%]
  else
    goto <bb 5>; [70.00%]

  <bb 3> [local count: 80530636]:
  if (len_16(D) != 0)
    goto <bb 4>; [0.00%]
  else
    goto <bb 5>; [100.00%]

  <bb 4> [count: 0]:
  __builtin_unreachable ();

  <bb 5> [local count: 268435456]:
  len_17 = len_16(D) & 31;
  goto <bb 10>; [100.00%]

  <bb 6> [local count: 805306368]:
  if (align_20(D) == 1)
    goto <bb 7>; [34.00%]
  else
    goto <bb 8>; [66.00%]

  <bb 7> [local count: 273804168]:
  _41 = MEM[(const xxh_unalign64 *)ptr_11];
  goto <bb 9>; [100.00%]

  <bb 8> [local count: 531502200]:
  _42 = MEM[(const xxh_u64 *)ptr_11];

  <bb 9> [local count: 805306368]:
  # _43 = PHI <_41(7), _42(8)>
  _26 = _43 * 14029467366897019727;
  acc_33 = _26 r>> 33;
  acc_32 = acc_33 * 11400714785074694791;
  ptr_34 = ptr_11 + 8;
  hash_35 = hash_9 ^ acc_32;
  _1 = hash_35 r>> 37;
  _2 = _1 * 11400714785074694791;
  hash_36 = _2 + 9650029242287828579;
  len_37 = len_13 + 18446744073709551608;

  <bb 10> [local count: 1073741824]:
  # hash_9 = PHI <hash_18(D)(5), hash_36(9)>
  # ptr_11 = PHI <ptr_15(D)(5), ptr_34(9)>
  # len_13 = PHI <len_17(5), len_37(9)>
  if (len_13 > 7)
    goto <bb 6>; [75.00%]
  else
    goto <bb 11>; [25.00%]

  <bb 11> [local count: 268435456]:
  if (len_13 > 3)
    goto <bb 12>; [50.00%]
  else
    goto <bb 16>; [50.00%]

  <bb 12> [local count: 134217728]:
  if (align_20(D) == 1)
    goto <bb 13>; [34.00%]
  else
    goto <bb 14>; [66.00%]

  <bb 13> [local count: 45634028]:
  _44 = MEM[(const xxh_unalign32 *)ptr_11];
  goto <bb 15>; [100.00%]

  <bb 14> [local count: 88583700]:
  _45 = MEM[(const xxh_u32 *)ptr_11];

  <bb 15> [local count: 134217728]:
  # _46 = PHI <_44(13), _45(14)>
  _3 = (long long unsigned int) _46;
  _21 = _3 * 11400714785074694791;
  hash_22 = hash_9 ^ _21;
  ptr_23 = ptr_11 + 4;
  _4 = hash_22 r>> 41;
  _5 = _4 * 14029467366897019727;
  hash_24 = _5 + 1609587929392839161;
  len_25 = len_13 + 18446744073709551612;

  <bb 16> [local count: 268435456]:
  # hash_40 = PHI <hash_9(11), hash_24(15)>
  # ptr_39 = PHI <ptr_11(11), ptr_23(15)>
  # len_38 = PHI <len_13(11), len_25(15)>
  goto <bb 18>; [100.00%]

  <bb 17> [local count: 805306368]:
  ptr_27 = ptr_12 + 1;
  _6 = *ptr_12;
  _7 = (long long unsigned int) _6;
  _28 = _7 * 2870177450012600261;
  hash_29 = hash_10 ^ _28;
  _8 = hash_29 r>> 53;
  hash_30 = _8 * 11400714785074694791;
  len_31 = len_14 + 18446744073709551615;

  <bb 18> [local count: 1073741824]:
  # hash_10 = PHI <hash_40(16), hash_30(17)>
  # ptr_12 = PHI <ptr_39(16), ptr_27(17)>
  # len_14 = PHI <len_38(16), len_31(17)>
  if (len_14 != 0)
    goto <bb 17>; [75.00%]
  else
    goto <bb 19>; [25.00%]

  <bb 19> [local count: 268435456]:
  _47 = hash_10 >> 33;
  hash_48 = hash_10 ^ _47;
  hash_49 = hash_48 * 14029467366897019727;
  _50 = hash_49 >> 29;
  hash_51 = hash_49 ^ _50;
  hash_52 = hash_51 * 1609587929392839161;
  _53 = hash_52 >> 32;
  hash_54 = hash_52 ^ _53;
  return hash_54;

}



;; Function XXH_versionNumber (XXH_versionNumber, funcdef_no=12, decl_uid=2172, cgraph_uid=13, symbol_order=12)

Modification phase of node XXH_versionNumber/12
__attribute__((const))
unsigned int XXH_versionNumber ()
{
  <bb 2> [local count: 1073741824]:
  return 803;

}



;; Function XXH32 (XXH32, funcdef_no=20, decl_uid=2281, cgraph_uid=21, symbol_order=20)

Modification phase of node XXH32/20
__attribute__((pure))
XXH32_hash_t XXH32 (const void * input, size_t len, XXH32_hash_t seed)
{
  XXH32_hash_t _5;

  <bb 2> [local count: 1073741824]:
  _5 = XXH32_endian_align (input_2(D), len_3(D), seed_4(D), 1);
  return _5;

}



;; Function XXH32_createState (XXH32_createState, funcdef_no=21, decl_uid=2285, cgraph_uid=22, symbol_order=21)

Modification phase of node XXH32_createState/21
__attribute__((malloc))
struct XXH32_state_t * XXH32_createState ()
{
  void * _2;

  <bb 2> [local count: 1073741824]:
  _2 = malloc (48);
  return _2;

}



;; Function XXH32_freeState (XXH32_freeState, funcdef_no=22, decl_uid=2287, cgraph_uid=23, symbol_order=22)

Modification phase of node XXH32_freeState/22
XXH_errorcode XXH32_freeState (struct XXH32_state_t * statePtr)
{
  <bb 2> [local count: 1073741824]:
  free (statePtr_2(D));
  return 0;

}



;; Function XXH32_copyState (XXH32_copyState, funcdef_no=23, decl_uid=2290, cgraph_uid=24, symbol_order=23)

Modification phase of node XXH32_copyState/23
void XXH32_copyState (struct XXH32_state_t * dstState, const struct XXH32_state_t * srcState)
{
  <bb 2> [local count: 1073741824]:
  memcpy (dstState_2(D), srcState_3(D), 48);
  return;

}



;; Function XXH32_reset (XXH32_reset, funcdef_no=24, decl_uid=2293, cgraph_uid=25, symbol_order=24)

Modification phase of node XXH32_reset/24
XXH_errorcode XXH32_reset (struct XXH32_state_t * statePtr, XXH32_hash_t seed)
{
  unsigned int _5;
  unsigned int _6;
  unsigned int _7;

  <bb 2> [local count: 1073741824]:
  if (statePtr_1(D) == 0B)
    goto <bb 3>; [0.00%]
  else
    goto <bb 4>; [100.00%]

  <bb 3> [count: 0]:
  __builtin_unreachable ();

  <bb 4> [local count: 1073741824]:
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

Modification phase of node XXH32_update/25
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

Modification phase of node XXH32_digest/26
__attribute__((pure))
XXH32_hash_t XXH32_digest (const struct XXH32_state_t * state)
{
  xxh_u32 h32;
  unsigned int _1;
  const XXH32_hash_t[4] * _2;
  unsigned int _3;
  unsigned int _4;
  unsigned int _5;
  long unsigned int _6;
  const unsigned char[16] * _7;
  XXH32_hash_t _14;

  <bb 2> [local count: 1073741824]:
  _1 = state_10(D)->large_len;
  if (_1 != 0)
    goto <bb 3>; [50.00%]
  else
    goto <bb 4>; [50.00%]

  <bb 3> [local count: 536870912]:
  _2 = &state_10(D)->acc;
  h32_12 = XXH32_mergeAccs (_2);
  goto <bb 5>; [100.00%]

  <bb 4> [local count: 536870912]:
  _3 = state_10(D)->acc[2];
  h32_11 = _3 + 374761393;

  <bb 5> [local count: 1073741824]:
  # h32_8 = PHI <h32_12(3), h32_11(4)>
  _4 = state_10(D)->total_len_32;
  h32_13 = _4 + h32_8;
  _5 = state_10(D)->bufferedSize;
  _6 = (long unsigned int) _5;
  _7 = &state_10(D)->buffer;
  _14 = XXH32_finalize (h32_13, _7, _6, 0);
  return _14;

}



;; Function XXH32_canonicalFromHash (XXH32_canonicalFromHash, funcdef_no=27, decl_uid=2305, cgraph_uid=28, symbol_order=27)

Modification phase of node XXH32_canonicalFromHash/27
void XXH32_canonicalFromHash (struct XXH32_canonical_t * dst, XXH32_hash_t hash)
{
  unsigned int _1;

  <bb 2> [local count: 1073741824]:
  _1 = __builtin_bswap32 (hash_5(D));
  MEM <unsigned int> [(char * {ref-all})dst_3(D)] = _1;
  return;

}



;; Function XXH32_hashFromCanonical (XXH32_hashFromCanonical, funcdef_no=28, decl_uid=2307, cgraph_uid=29, symbol_order=28)

Modification phase of node XXH32_hashFromCanonical/28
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

Modification phase of node XXH64/41
__attribute__((pure))
XXH64_hash_t XXH64 (const void * input, size_t len, XXH64_hash_t seed)
{
  XXH64_hash_t _5;

  <bb 2> [local count: 1073741824]:
  _5 = XXH64_endian_align (input_2(D), len_3(D), seed_4(D), 1);
  return _5;

}



;; Function XXH64_createState (XXH64_createState, funcdef_no=42, decl_uid=2316, cgraph_uid=43, symbol_order=42)

Modification phase of node XXH64_createState/42
__attribute__((malloc))
struct XXH64_state_t * XXH64_createState ()
{
  void * _2;

  <bb 2> [local count: 1073741824]:
  _2 = malloc (88);
  return _2;

}



;; Function XXH64_freeState (XXH64_freeState, funcdef_no=51, decl_uid=2318, cgraph_uid=44, symbol_order=43)

Modification phase of node XXH64_freeState/43
XXH_errorcode XXH64_freeState (struct XXH64_state_t * statePtr)
{
  XXH_errorcode retval.57;

  <bb 2> [local count: 1073741824]:
  retval.57_4 = XXH32_freeState (statePtr_2(D)); [tail call]
  return retval.57_4;

}



;; Function XXH64_copyState (XXH64_copyState, funcdef_no=44, decl_uid=2321, cgraph_uid=45, symbol_order=44)

Modification phase of node XXH64_copyState/44
void XXH64_copyState (struct XXH64_state_t * dstState, const struct XXH64_state_t * srcState)
{
  <bb 2> [local count: 1073741824]:
  memcpy (dstState_2(D), srcState_3(D), 88);
  return;

}



;; Function XXH64_reset (XXH64_reset, funcdef_no=45, decl_uid=2324, cgraph_uid=46, symbol_order=45)

Modification phase of node XXH64_reset/45
XXH_errorcode XXH64_reset (struct XXH64_state_t * statePtr, XXH64_hash_t seed)
{
  long long unsigned int _5;
  long long unsigned int _6;
  long long unsigned int _7;

  <bb 2> [local count: 1073741824]:
  if (statePtr_1(D) == 0B)
    goto <bb 3>; [0.00%]
  else
    goto <bb 4>; [100.00%]

  <bb 3> [count: 0]:
  __builtin_unreachable ();

  <bb 4> [local count: 1073741824]:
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

Modification phase of node XXH64_update/46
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

Modification phase of node XXH64_digest/47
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

Modification phase of node XXH64_canonicalFromHash/48
void XXH64_canonicalFromHash (struct XXH64_canonical_t * dst, XXH64_hash_t hash)
{
  long unsigned int _1;

  <bb 2> [local count: 1073741824]:
  _1 = __builtin_bswap64 (hash_5(D));
  MEM <unsigned long> [(char * {ref-all})dst_3(D)] = _1;
  return;

}



;; Function XXH64_hashFromCanonical (XXH64_hashFromCanonical, funcdef_no=49, decl_uid=2338, cgraph_uid=50, symbol_order=49)

Modification phase of node XXH64_hashFromCanonical/49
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


