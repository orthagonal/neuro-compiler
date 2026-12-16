
;; Function XXH_versionNumber (XXH_versionNumber, funcdef_no=12, decl_uid=2172, cgraph_uid=13, symbol_order=12)

__attribute__((const))
unsigned int XXH_versionNumber ()
{
  unsigned int D.2876;

  D.2876 = 803;
  goto <D.2877>;
  <D.2877>:
  return D.2876;
}



;; Function XXH32 (XXH32, funcdef_no=20, decl_uid=2281, cgraph_uid=21, symbol_order=20)

__attribute__((pure))
XXH32_hash_t XXH32 (const void * input, size_t len, XXH32_hash_t seed)
{
  XXH32_hash_t D.2882;

  if (0 != 0) goto <D.2878>; else goto <D.2879>;
  <D.2878>:
  input.0_1 = (long unsigned int) input;
  _2 = input.0_1 & 3;
  if (_2 == 0) goto <D.2880>; else goto <D.2881>;
  <D.2880>:
  D.2882 = XXH32_endian_align (input, len, seed, 0);
  // predicted unlikely by early return (on trees) predictor.
  goto <D.2883>;
  <D.2881>:
  <D.2879>:
  D.2882 = XXH32_endian_align (input, len, seed, 1);
  goto <D.2883>;
  <D.2883>:
  return D.2882;
}



;; Function XXH32_endian_align (XXH32_endian_align, funcdef_no=19, decl_uid=2717, cgraph_uid=20, symbol_order=19)

__attribute__((pure, unused))
xxh_u32 XXH32_endian_align (const xxh_u8 * input, size_t len, xxh_u32 seed, XXH_alignment align)
{
  xxh_u32 acc[4];
  xxh_u32 h32;
  xxh_u32 D.2891;

  if (input == 0B) goto <D.2884>; else goto <D.2885>;
  <D.2884>:
  if (len != 0) goto <D.2886>; else goto <D.2887>;
  <D.2886>:
  __builtin_unreachable ();
  <D.2887>:
  <D.2885>:
  if (len > 15) goto <D.2888>; else goto <D.2889>;
  <D.2888>:
  XXH32_initAccs (&acc, seed);
  input = XXH32_consumeLong (&acc, input, len, align);
  h32 = XXH32_mergeAccs (&acc);
  acc = {CLOBBER(eos)};
  goto <D.2890>;
  <D.2889>:
  h32 = seed + 374761393;
  <D.2890>:
  _1 = (unsigned int) len;
  h32 = h32 + _1;
  _2 = len & 15;
  D.2891 = XXH32_finalize (h32, input, _2, align);
  goto <D.2892>;
  <D.2892>:
  return D.2891;
}



;; Function XXH32_initAccs (XXH32_initAccs, funcdef_no=15, decl_uid=2628, cgraph_uid=16, symbol_order=15)

__attribute__((unused))
void XXH32_initAccs (xxh_u32 * acc, xxh_u32 seed)
{
  if (acc == 0B) goto <D.2893>; else goto <D.2894>;
  <D.2893>:
  __builtin_unreachable ();
  <D.2894>:
  _1 = seed + 606290984;
  *acc = _1;
  _2 = acc + 4;
  _3 = seed + 2246822519;
  *_2 = _3;
  _4 = acc + 8;
  *_4 = seed;
  _5 = acc + 12;
  _6 = seed + 1640531535;
  *_5 = _6;
  return;
}



;; Function XXH32_consumeLong (XXH32_consumeLong, funcdef_no=16, decl_uid=2634, cgraph_uid=17, symbol_order=16)

__attribute__((unused))
const xxh_u8 * XXH32_consumeLong (xxh_u32 * restrict acc, const xxh_u8 * restrict input, size_t len, XXH_alignment align)
{
  const xxh_u8 * const limit;
  const xxh_u8 * const bEnd;
  const xxh_u8 * D.2901;

  bEnd = input + len;
  limit = bEnd + 18446744073709551601;
  if (acc == 0B) goto <D.2895>; else goto <D.2896>;
  <D.2895>:
  __builtin_unreachable ();
  <D.2896>:
  if (input == 0B) goto <D.2897>; else goto <D.2898>;
  <D.2897>:
  __builtin_unreachable ();
  <D.2898>:
  if (len <= 15) goto <D.2899>; else goto <D.2900>;
  <D.2899>:
  __builtin_unreachable ();
  <D.2900>:
  <D.2640>:
  _1 = XXH_readLE32_align (input, align);
  _2 = *acc;
  _3 = XXH32_round (_2, _1);
  *acc = _3;
  input = input + 4;
  _4 = XXH_readLE32_align (input, align);
  _5 = acc + 4;
  _6 = *_5;
  _7 = acc + 4;
  _8 = XXH32_round (_6, _4);
  *_7 = _8;
  input = input + 4;
  _9 = XXH_readLE32_align (input, align);
  _10 = acc + 8;
  _11 = *_10;
  _12 = acc + 8;
  _13 = XXH32_round (_11, _9);
  *_12 = _13;
  input = input + 4;
  _14 = XXH_readLE32_align (input, align);
  _15 = acc + 12;
  _16 = *_15;
  _17 = acc + 12;
  _18 = XXH32_round (_16, _14);
  *_17 = _18;
  input = input + 4;
  if (input < limit) goto <D.2640>; else goto <D.2638>;
  <D.2638>:
  D.2901 = input;
  goto <D.2902>;
  <D.2902>:
  return D.2901;
}



;; Function XXH_readLE32_align (XXH_readLE32_align, funcdef_no=11, decl_uid=2614, cgraph_uid=12, symbol_order=11)

__attribute__((unused))
xxh_u32 XXH_readLE32_align (const void * ptr, XXH_alignment align)
{
  xxh_u32 D.2905;

  if (align == 1) goto <D.2903>; else goto <D.2904>;
  <D.2903>:
  D.2905 = XXH_readLE32 (ptr);
  // predicted unlikely by early return (on trees) predictor.
  goto <D.2906>;
  <D.2904>:
  D.2905 = MEM[(const xxh_u32 *)ptr];
  // predicted unlikely by early return (on trees) predictor.
  goto <D.2906>;
  <D.2906>:
  return D.2905;
}



;; Function XXH_readLE32 (XXH_readLE32, funcdef_no=9, decl_uid=2607, cgraph_uid=10, symbol_order=9)

__attribute__((unused))
xxh_u32 XXH_readLE32 (const void * ptr)
{
  xxh_u32 D.2907;

  D.2907 = XXH_read32 (ptr);
  goto <D.2908>;
  <D.2908>:
  return D.2907;
}



;; Function XXH_read32 (XXH_read32, funcdef_no=8, decl_uid=2599, cgraph_uid=9, symbol_order=8)

xxh_u32 XXH_read32 (const void * ptr)
{
  xxh_u32 D.2909;

  D.2909 = MEM[(const xxh_unalign32 *)ptr];
  goto <D.2910>;
  <D.2910>:
  return D.2909;
}



;; Function XXH32_round (XXH32_round, funcdef_no=13, decl_uid=2621, cgraph_uid=14, symbol_order=13)

xxh_u32 XXH32_round (xxh_u32 acc, xxh_u32 input)
{
  xxh_u32 D.2911;

  _1 = input * 2246822519;
  acc = acc + _1;
  acc = acc r>> 19;
  acc = acc * 2654435761;
  D.2911 = acc;
  goto <D.2912>;
  <D.2912>:
  return D.2911;
}



;; Function XXH32_mergeAccs (XXH32_mergeAccs, funcdef_no=17, decl_uid=2642, cgraph_uid=18, symbol_order=17)

__attribute__((pure, unused))
xxh_u32 XXH32_mergeAccs (const xxh_u32 * acc)
{
  xxh_u32 D.2915;

  if (acc == 0B) goto <D.2913>; else goto <D.2914>;
  <D.2913>:
  __builtin_unreachable ();
  <D.2914>:
  _1 = *acc;
  _2 = _1 r>> 31;
  _3 = acc + 4;
  _4 = *_3;
  _5 = _4 r>> 25;
  _6 = _2 + _5;
  _7 = acc + 8;
  _8 = *_7;
  _9 = _8 r>> 20;
  _10 = _6 + _9;
  _11 = acc + 12;
  _12 = *_11;
  _13 = _12 r>> 14;
  D.2915 = _10 + _13;
  goto <D.2916>;
  <D.2916>:
  return D.2915;
}



;; Function XXH32_finalize (XXH32_finalize, funcdef_no=18, decl_uid=2648, cgraph_uid=19, symbol_order=18)

__attribute__((pure))
xxh_u32 XXH32_finalize (xxh_u32 hash, const xxh_u8 * ptr, size_t len, XXH_alignment align)
{
  unsigned int D.2943;
  unsigned int D.2942;
  unsigned int D.2941;
  unsigned int D.2940;
  unsigned int D.2939;
  unsigned int D.2938;
  unsigned int D.2937;
  unsigned int D.2936;
  unsigned int D.2935;
  unsigned int D.2934;
  unsigned int D.2933;
  unsigned int D.2932;
  unsigned int D.2931;
  unsigned int D.2930;
  unsigned int D.2929;
  unsigned int D.2928;
  unsigned int D.2927;
  unsigned int D.2926;
  xxh_u32 D.2925;
  unsigned int D.2924;
  unsigned int D.2923;

  if (ptr == 0B) goto <D.2917>; else goto <D.2918>;
  <D.2917>:
  if (len != 0) goto <D.2919>; else goto <D.2920>;
  <D.2919>:
  __builtin_unreachable ();
  <D.2920>:
  <D.2918>:
  if (1 != 0) goto <D.2921>; else goto <D.2922>;
  <D.2921>:
  len = len & 15;
  goto <D.2667>;
  <D.2670>:
  _1 = XXH_readLE32_align (ptr, align);
  D.2923 = _1 * 3266489917;
  hash = D.2923 + hash;
  ptr = ptr + 4;
  _2 = hash r>> 15;
  hash = _2 * 668265263;
  len = len + 18446744073709551612;
  <D.2667>:
  if (len > 3) goto <D.2670>; else goto <D.2666>;
  <D.2666>:
  goto <D.2672>;
  <D.2675>:
  ptr.1_3 = ptr;
  ptr = ptr.1_3 + 1;
  _4 = *ptr.1_3;
  _5 = (unsigned int) _4;
  D.2924 = _5 * 374761393;
  hash = D.2924 + hash;
  _6 = hash r>> 21;
  hash = _6 * 2654435761;
  len = len + 18446744073709551615;
  <D.2672>:
  if (len != 0) goto <D.2675>; else goto <D.2671>;
  <D.2671>:
  D.2925 = XXH32_avalanche (hash);
  // predicted unlikely by early return (on trees) predictor.
  goto <D.2947>;
  <D.2922>:
  _7 = len & 15;
  switch (_7) <default: <D.2944>, case 0: <D.2665>, case 1: <D.2664>, case 2: <D.2663>, case 3: <D.2662>, case 4: <D.2652>, case 5: <D.2655>, case 6: <D.2658>, case 7: <D.2661>, case 8: <D.2651>, case 9: <D.2654>, case 10: <D.2657>, case 11: <D.2660>, case 12: <D.2650>, case 13: <D.2653>, case 14: <D.2656>, case 15: <D.2659>>
  <D.2650>:
  _8 = XXH_readLE32_align (ptr, align);
  D.2926 = _8 * 3266489917;
  hash = D.2926 + hash;
  ptr = ptr + 4;
  _9 = hash r>> 15;
  hash = _9 * 668265263;
  <D.2651>:
  _10 = XXH_readLE32_align (ptr, align);
  D.2927 = _10 * 3266489917;
  hash = D.2927 + hash;
  ptr = ptr + 4;
  _11 = hash r>> 15;
  hash = _11 * 668265263;
  <D.2652>:
  _12 = XXH_readLE32_align (ptr, align);
  D.2928 = _12 * 3266489917;
  hash = D.2928 + hash;
  ptr = ptr + 4;
  _13 = hash r>> 15;
  hash = _13 * 668265263;
  D.2925 = XXH32_avalanche (hash);
  // predicted unlikely by early return (on trees) predictor.
  goto <D.2947>;
  <D.2653>:
  _14 = XXH_readLE32_align (ptr, align);
  D.2929 = _14 * 3266489917;
  hash = D.2929 + hash;
  ptr = ptr + 4;
  _15 = hash r>> 15;
  hash = _15 * 668265263;
  <D.2654>:
  _16 = XXH_readLE32_align (ptr, align);
  D.2930 = _16 * 3266489917;
  hash = D.2930 + hash;
  ptr = ptr + 4;
  _17 = hash r>> 15;
  hash = _17 * 668265263;
  <D.2655>:
  _18 = XXH_readLE32_align (ptr, align);
  D.2931 = _18 * 3266489917;
  hash = D.2931 + hash;
  ptr = ptr + 4;
  _19 = hash r>> 15;
  hash = _19 * 668265263;
  ptr.2_20 = ptr;
  ptr = ptr.2_20 + 1;
  _21 = *ptr.2_20;
  _22 = (unsigned int) _21;
  D.2932 = _22 * 374761393;
  hash = D.2932 + hash;
  _23 = hash r>> 21;
  hash = _23 * 2654435761;
  D.2925 = XXH32_avalanche (hash);
  // predicted unlikely by early return (on trees) predictor.
  goto <D.2947>;
  <D.2656>:
  _24 = XXH_readLE32_align (ptr, align);
  D.2933 = _24 * 3266489917;
  hash = D.2933 + hash;
  ptr = ptr + 4;
  _25 = hash r>> 15;
  hash = _25 * 668265263;
  <D.2657>:
  _26 = XXH_readLE32_align (ptr, align);
  D.2934 = _26 * 3266489917;
  hash = D.2934 + hash;
  ptr = ptr + 4;
  _27 = hash r>> 15;
  hash = _27 * 668265263;
  <D.2658>:
  _28 = XXH_readLE32_align (ptr, align);
  D.2935 = _28 * 3266489917;
  hash = D.2935 + hash;
  ptr = ptr + 4;
  _29 = hash r>> 15;
  hash = _29 * 668265263;
  ptr.3_30 = ptr;
  ptr = ptr.3_30 + 1;
  _31 = *ptr.3_30;
  _32 = (unsigned int) _31;
  D.2936 = _32 * 374761393;
  hash = D.2936 + hash;
  _33 = hash r>> 21;
  hash = _33 * 2654435761;
  ptr.4_34 = ptr;
  ptr = ptr.4_34 + 1;
  _35 = *ptr.4_34;
  _36 = (unsigned int) _35;
  D.2937 = _36 * 374761393;
  hash = D.2937 + hash;
  _37 = hash r>> 21;
  hash = _37 * 2654435761;
  D.2925 = XXH32_avalanche (hash);
  // predicted unlikely by early return (on trees) predictor.
  goto <D.2947>;
  <D.2659>:
  _38 = XXH_readLE32_align (ptr, align);
  D.2938 = _38 * 3266489917;
  hash = D.2938 + hash;
  ptr = ptr + 4;
  _39 = hash r>> 15;
  hash = _39 * 668265263;
  <D.2660>:
  _40 = XXH_readLE32_align (ptr, align);
  D.2939 = _40 * 3266489917;
  hash = D.2939 + hash;
  ptr = ptr + 4;
  _41 = hash r>> 15;
  hash = _41 * 668265263;
  <D.2661>:
  _42 = XXH_readLE32_align (ptr, align);
  D.2940 = _42 * 3266489917;
  hash = D.2940 + hash;
  ptr = ptr + 4;
  _43 = hash r>> 15;
  hash = _43 * 668265263;
  <D.2662>:
  ptr.5_44 = ptr;
  ptr = ptr.5_44 + 1;
  _45 = *ptr.5_44;
  _46 = (unsigned int) _45;
  D.2941 = _46 * 374761393;
  hash = D.2941 + hash;
  _47 = hash r>> 21;
  hash = _47 * 2654435761;
  <D.2663>:
  ptr.6_48 = ptr;
  ptr = ptr.6_48 + 1;
  _49 = *ptr.6_48;
  _50 = (unsigned int) _49;
  D.2942 = _50 * 374761393;
  hash = D.2942 + hash;
  _51 = hash r>> 21;
  hash = _51 * 2654435761;
  <D.2664>:
  ptr.7_52 = ptr;
  ptr = ptr.7_52 + 1;
  _53 = *ptr.7_52;
  _54 = (unsigned int) _53;
  D.2943 = _54 * 374761393;
  hash = D.2943 + hash;
  _55 = hash r>> 21;
  hash = _55 * 2654435761;
  <D.2665>:
  D.2925 = XXH32_avalanche (hash);
  // predicted unlikely by early return (on trees) predictor.
  goto <D.2947>;
  <D.2944>:
  if (1 != 0) goto <D.2945>; else goto <D.2946>;
  <D.2945>:
  __builtin_unreachable ();
  <D.2946>:
  D.2925 = hash;
  // predicted unlikely by early return (on trees) predictor.
  goto <D.2947>;
  <D.2947>:
  return D.2925;
}



;; Function XXH32_avalanche (XXH32_avalanche, funcdef_no=14, decl_uid=2624, cgraph_uid=15, symbol_order=14)

xxh_u32 XXH32_avalanche (xxh_u32 hash)
{
  xxh_u32 D.2948;

  _1 = hash >> 15;
  hash = hash ^ _1;
  hash = hash * 2246822519;
  _2 = hash >> 13;
  hash = hash ^ _2;
  hash = hash * 3266489917;
  _3 = hash >> 16;
  hash = hash ^ _3;
  D.2948 = hash;
  goto <D.2949>;
  <D.2949>:
  return D.2948;
}



;; Function XXH32_createState (XXH32_createState, funcdef_no=21, decl_uid=2285, cgraph_uid=22, symbol_order=21)

__attribute__((malloc))
struct XXH32_state_t * XXH32_createState ()
{
  struct XXH32_state_t * D.2950;

  D.2950 = XXH_malloc (48);
  goto <D.2951>;
  <D.2951>:
  return D.2950;
}



;; Function XXH_malloc (XXH_malloc, funcdef_no=5, decl_uid=2505, cgraph_uid=6, symbol_order=5)

__attribute__((malloc))
void * XXH_malloc (size_t s)
{
  void * D.2952;

  D.2952 = malloc (s);
  goto <D.2953>;
  <D.2953>:
  return D.2952;
}



;; Function XXH32_freeState (XXH32_freeState, funcdef_no=22, decl_uid=2287, cgraph_uid=23, symbol_order=22)

XXH_errorcode XXH32_freeState (struct XXH32_state_t * statePtr)
{
  XXH_errorcode D.2954;

  XXH_free (statePtr);
  D.2954 = 0;
  goto <D.2955>;
  <D.2955>:
  return D.2954;
}



;; Function XXH_free (XXH_free, funcdef_no=6, decl_uid=2508, cgraph_uid=7, symbol_order=6)

void XXH_free (void * p)
{
  free (p);
  return;
}



;; Function XXH32_copyState (XXH32_copyState, funcdef_no=23, decl_uid=2290, cgraph_uid=24, symbol_order=23)

void XXH32_copyState (struct XXH32_state_t * dstState, const struct XXH32_state_t * srcState)
{
  XXH_memcpy (dstState, srcState, 48);
  return;
}



;; Function XXH_memcpy (XXH_memcpy, funcdef_no=7, decl_uid=2594, cgraph_uid=8, symbol_order=7)

void * XXH_memcpy (void * dest, const void * src, size_t size)
{
  void * D.2956;

  D.2956 = memcpy (dest, src, size);
  goto <D.2957>;
  <D.2957>:
  return D.2956;
}



;; Function XXH32_reset (XXH32_reset, funcdef_no=24, decl_uid=2293, cgraph_uid=25, symbol_order=24)

XXH_errorcode XXH32_reset (struct XXH32_state_t * statePtr, XXH32_hash_t seed)
{
  XXH_errorcode D.2960;

  if (statePtr == 0B) goto <D.2958>; else goto <D.2959>;
  <D.2958>:
  __builtin_unreachable ();
  <D.2959>:
  memset (statePtr, 0, 48);
  _1 = &statePtr->acc;
  XXH32_initAccs (_1, seed);
  D.2960 = 0;
  goto <D.2961>;
  <D.2961>:
  return D.2960;
}



;; Function XXH32_update (XXH32_update, funcdef_no=25, decl_uid=2297, cgraph_uid=26, symbol_order=25)

XXH_errorcode XXH32_update (struct XXH32_state_t * state, const void * input, size_t len)
{
  const xxh_u8 * const bEnd;
  const xxh_u8 * xinput;
  XXH_errorcode D.2966;

  if (input == 0B) goto <D.2962>; else goto <D.2963>;
  <D.2962>:
  if (len != 0) goto <D.2964>; else goto <D.2965>;
  <D.2964>:
  __builtin_unreachable ();
  <D.2965>:
  D.2966 = 0;
  // predicted unlikely by early return (on trees) predictor.
  goto <D.2979>;
  <D.2963>:
  _1 = state->total_len_32;
  _2 = (unsigned int) len;
  _3 = _1 + _2;
  state->total_len_32 = _3;
  _4 = state->large_len;
  _5 = len > 15;
  _6 = state->total_len_32;
  _7 = _6 > 15;
  _8 = _5 | _7;
  _9 = (unsigned int) _8;
  _10 = _4 | _9;
  state->large_len = _10;
  _11 = state->bufferedSize;
  if (_11 > 15) goto <D.2967>; else goto <D.2968>;
  <D.2967>:
  __builtin_unreachable ();
  <D.2968>:
  _12 = state->bufferedSize;
  _13 = (long unsigned int) _12;
  _14 = 16 - _13;
  if (len < _14) goto <D.2969>; else goto <D.2970>;
  <D.2969>:
  _15 = &state->buffer;
  _16 = state->bufferedSize;
  _17 = (sizetype) _16;
  _18 = _15 + _17;
  XXH_memcpy (_18, input, len);
  _19 = state->bufferedSize;
  _20 = (unsigned int) len;
  _21 = _19 + _20;
  state->bufferedSize = _21;
  D.2966 = 0;
  // predicted unlikely by early return (on trees) predictor.
  goto <D.2979>;
  <D.2970>:
  xinput = input;
  bEnd = xinput + len;
  _22 = state->bufferedSize;
  if (_22 != 0) goto <D.2971>; else goto <D.2972>;
  <D.2971>:
  _23 = state->bufferedSize;
  _24 = (long unsigned int) _23;
  _25 = 16 - _24;
  _26 = &state->buffer;
  _27 = state->bufferedSize;
  _28 = (sizetype) _27;
  _29 = _26 + _28;
  XXH_memcpy (_29, xinput, _25);
  _30 = state->bufferedSize;
  _31 = (long unsigned int) _30;
  _32 = 16 - _31;
  xinput = xinput + _32;
  _33 = &state->buffer;
  _34 = &state->acc;
  XXH32_consumeLong (_34, _33, 16, 0);
  state->bufferedSize = 0;
  <D.2972>:
  if (xinput > bEnd) goto <D.2973>; else goto <D.2974>;
  <D.2973>:
  __builtin_unreachable ();
  <D.2974>:
  _35 = bEnd - xinput;
  _36 = (long unsigned int) _35;
  if (_36 > 15) goto <D.2975>; else goto <D.2976>;
  <D.2975>:
  _37 = bEnd - xinput;
  _38 = (long unsigned int) _37;
  _39 = &state->acc;
  xinput = XXH32_consumeLong (_39, xinput, _38, 1);
  <D.2976>:
  if (xinput < bEnd) goto <D.2977>; else goto <D.2978>;
  <D.2977>:
  _40 = bEnd - xinput;
  _41 = (long unsigned int) _40;
  _42 = &state->buffer;
  XXH_memcpy (_42, xinput, _41);
  _43 = bEnd - xinput;
  _44 = (unsigned int) _43;
  state->bufferedSize = _44;
  <D.2978>:
  D.2966 = 0;
  goto <D.2979>;
  <D.2979>:
  return D.2966;
}



;; Function XXH32_digest (XXH32_digest, funcdef_no=26, decl_uid=2299, cgraph_uid=27, symbol_order=26)

__attribute__((pure))
XXH32_hash_t XXH32_digest (const struct XXH32_state_t * state)
{
  xxh_u32 h32;
  XXH32_hash_t D.2983;

  _1 = state->large_len;
  if (_1 != 0) goto <D.2980>; else goto <D.2981>;
  <D.2980>:
  _2 = &state->acc;
  h32 = XXH32_mergeAccs (_2);
  goto <D.2982>;
  <D.2981>:
  _3 = state->acc[2];
  h32 = _3 + 374761393;
  <D.2982>:
  _4 = state->total_len_32;
  h32 = h32 + _4;
  _5 = state->bufferedSize;
  _6 = (long unsigned int) _5;
  _7 = &state->buffer;
  D.2983 = XXH32_finalize (h32, _7, _6, 0);
  goto <D.2984>;
  <D.2984>:
  return D.2983;
}



;; Function XXH32_canonicalFromHash (XXH32_canonicalFromHash, funcdef_no=27, decl_uid=2305, cgraph_uid=28, symbol_order=27)

void XXH32_canonicalFromHash (struct XXH32_canonical_t * dst, XXH32_hash_t hash)
{
  if (1 != 0) goto <D.2985>; else goto <D.2986>;
  <D.2985>:
  hash.8_1 = hash;
  _2 = __builtin_bswap32 (hash.8_1);
  hash = _2;
  <D.2986>:
  XXH_memcpy (dst, &hash, 4);
  return;
}



;; Function XXH32_hashFromCanonical (XXH32_hashFromCanonical, funcdef_no=28, decl_uid=2307, cgraph_uid=29, symbol_order=28)

__attribute__((pure))
XXH32_hash_t XXH32_hashFromCanonical (const struct XXH32_canonical_t * src)
{
  XXH32_hash_t D.2987;

  D.2987 = XXH_readBE32 (src);
  goto <D.2988>;
  <D.2988>:
  return D.2987;
}



;; Function XXH_readBE32 (XXH_readBE32, funcdef_no=10, decl_uid=2610, cgraph_uid=11, symbol_order=10)

xxh_u32 XXH_readBE32 (const void * ptr)
{
  xxh_u32 D.2989;

  _1 = XXH_read32 (ptr);
  D.2989 = __builtin_bswap32 (_1);
  goto <D.2990>;
  <D.2990>:
  return D.2989;
}



;; Function XXH64 (XXH64, funcdef_no=41, decl_uid=2312, cgraph_uid=42, symbol_order=41)

__attribute__((pure))
XXH64_hash_t XXH64 (const void * input, size_t len, XXH64_hash_t seed)
{
  XXH64_hash_t D.2995;

  if (0 != 0) goto <D.2991>; else goto <D.2992>;
  <D.2991>:
  input.9_1 = (long unsigned int) input;
  _2 = input.9_1 & 7;
  if (_2 == 0) goto <D.2993>; else goto <D.2994>;
  <D.2993>:
  D.2995 = XXH64_endian_align (input, len, seed, 0);
  // predicted unlikely by early return (on trees) predictor.
  goto <D.2996>;
  <D.2994>:
  <D.2992>:
  D.2995 = XXH64_endian_align (input, len, seed, 1);
  goto <D.2996>;
  <D.2996>:
  return D.2995;
}



;; Function XXH64_endian_align (XXH64_endian_align, funcdef_no=40, decl_uid=2832, cgraph_uid=41, symbol_order=40)

__attribute__((pure, unused))
xxh_u64 XXH64_endian_align (const xxh_u8 * input, size_t len, xxh_u64 seed, XXH_alignment align)
{
  xxh_u64 acc[4];
  xxh_u64 h64;
  xxh_u64 D.3004;

  if (input == 0B) goto <D.2997>; else goto <D.2998>;
  <D.2997>:
  if (len != 0) goto <D.2999>; else goto <D.3000>;
  <D.2999>:
  __builtin_unreachable ();
  <D.3000>:
  <D.2998>:
  if (len > 31) goto <D.3001>; else goto <D.3002>;
  <D.3001>:
  XXH64_initAccs (&acc, seed);
  input = XXH64_consumeLong (&acc, input, len, align);
  h64 = XXH64_mergeAccs (&acc);
  acc = {CLOBBER(eos)};
  goto <D.3003>;
  <D.3002>:
  h64 = seed + 2870177450012600261;
  <D.3003>:
  h64 = h64 + len;
  D.3004 = XXH64_finalize (h64, input, len, align);
  goto <D.3005>;
  <D.3005>:
  return D.3004;
}



;; Function XXH64_initAccs (XXH64_initAccs, funcdef_no=36, decl_uid=2788, cgraph_uid=37, symbol_order=36)

__attribute__((unused))
void XXH64_initAccs (xxh_u64 * acc, xxh_u64 seed)
{
  if (acc == 0B) goto <D.3006>; else goto <D.3007>;
  <D.3006>:
  __builtin_unreachable ();
  <D.3007>:
  _1 = seed + 6983438078262162902;
  *acc = _1;
  _2 = acc + 8;
  _3 = seed + 14029467366897019727;
  *_2 = _3;
  _4 = acc + 16;
  *_4 = seed;
  _5 = acc + 24;
  _6 = seed + 7046029288634856825;
  *_5 = _6;
  return;
}



;; Function XXH64_consumeLong (XXH64_consumeLong, funcdef_no=37, decl_uid=2794, cgraph_uid=38, symbol_order=37)

__attribute__((unused))
const xxh_u8 * XXH64_consumeLong (xxh_u64 * restrict acc, const xxh_u8 * restrict input, size_t len, XXH_alignment align)
{
  size_t i;
  const xxh_u8 * const limit;
  const xxh_u8 * const bEnd;
  const xxh_u8 * D.3017;

  bEnd = input + len;
  limit = bEnd + 18446744073709551585;
  if (acc == 0B) goto <D.3008>; else goto <D.3009>;
  <D.3008>:
  __builtin_unreachable ();
  <D.3009>:
  if (input == 0B) goto <D.3010>; else goto <D.3011>;
  <D.3010>:
  __builtin_unreachable ();
  <D.3011>:
  if (len <= 31) goto <D.3012>; else goto <D.3013>;
  <D.3012>:
  __builtin_unreachable ();
  <D.3013>:
  <D.2805>:
  if (0 != 0) goto <D.3014>; else goto <D.3015>;
  <D.3014>:
  i = 0;
  goto <D.2804>;
  <D.2803>:
  _1 = XXH_readLE64_align (input, align);
  _2 = i * 8;
  _3 = acc + _2;
  _4 = *_3;
  _5 = i * 8;
  _6 = acc + _5;
  _7 = XXH64_round (_4, _1);
  *_6 = _7;
  input = input + 8;
  i = i + 1;
  <D.2804>:
  if (i <= 3) goto <D.2803>; else goto <D.2801>;
  <D.2801>:
  goto <D.3016>;
  <D.3015>:
  _8 = XXH_readLE64_align (input, align);
  _9 = *acc;
  _10 = XXH64_round (_9, _8);
  *acc = _10;
  input = input + 8;
  _11 = XXH_readLE64_align (input, align);
  _12 = acc + 8;
  _13 = *_12;
  _14 = acc + 8;
  _15 = XXH64_round (_13, _11);
  *_14 = _15;
  input = input + 8;
  _16 = XXH_readLE64_align (input, align);
  _17 = acc + 16;
  _18 = *_17;
  _19 = acc + 16;
  _20 = XXH64_round (_18, _16);
  *_19 = _20;
  input = input + 8;
  _21 = XXH_readLE64_align (input, align);
  _22 = acc + 24;
  _23 = *_22;
  _24 = acc + 24;
  _25 = XXH64_round (_23, _21);
  *_24 = _25;
  input = input + 8;
  <D.3016>:
  if (input < limit) goto <D.2805>; else goto <D.2799>;
  <D.2799>:
  D.3017 = input;
  goto <D.3018>;
  <D.3018>:
  return D.3017;
}



;; Function XXH_readLE64_align (XXH_readLE64_align, funcdef_no=32, decl_uid=2773, cgraph_uid=33, symbol_order=32)

__attribute__((unused))
xxh_u64 XXH_readLE64_align (const void * ptr, XXH_alignment align)
{
  xxh_u64 D.3021;

  if (align == 1) goto <D.3019>; else goto <D.3020>;
  <D.3019>:
  D.3021 = XXH_readLE64 (ptr);
  // predicted unlikely by early return (on trees) predictor.
  goto <D.3022>;
  <D.3020>:
  D.3021 = MEM[(const xxh_u64 *)ptr];
  // predicted unlikely by early return (on trees) predictor.
  goto <D.3022>;
  <D.3022>:
  return D.3021;
}



;; Function XXH_readLE64 (XXH_readLE64, funcdef_no=30, decl_uid=2766, cgraph_uid=31, symbol_order=30)

__attribute__((unused))
xxh_u64 XXH_readLE64 (const void * ptr)
{
  xxh_u64 D.3023;

  D.3023 = XXH_read64 (ptr);
  goto <D.3024>;
  <D.3024>:
  return D.3023;
}



;; Function XXH_read64 (XXH_read64, funcdef_no=29, decl_uid=2762, cgraph_uid=30, symbol_order=29)

xxh_u64 XXH_read64 (const void * ptr)
{
  xxh_u64 D.3025;

  D.3025 = MEM[(const xxh_unalign64 *)ptr];
  goto <D.3026>;
  <D.3026>:
  return D.3025;
}



;; Function XXH64_round (XXH64_round, funcdef_no=33, decl_uid=2777, cgraph_uid=34, symbol_order=33)

xxh_u64 XXH64_round (xxh_u64 acc, xxh_u64 input)
{
  xxh_u64 D.3027;

  _1 = input * 14029467366897019727;
  acc = acc + _1;
  acc = acc r>> 33;
  acc = acc * 11400714785074694791;
  D.3027 = acc;
  goto <D.3028>;
  <D.3028>:
  return D.3027;
}



;; Function XXH64_mergeAccs (XXH64_mergeAccs, funcdef_no=38, decl_uid=2807, cgraph_uid=39, symbol_order=38)

__attribute__((pure, unused))
xxh_u64 XXH64_mergeAccs (const xxh_u64 * acc)
{
  size_t i;
  xxh_u64 h64;
  xxh_u64 D.3034;

  if (acc == 0B) goto <D.3029>; else goto <D.3030>;
  <D.3029>:
  __builtin_unreachable ();
  <D.3030>:
  _1 = *acc;
  _2 = _1 r>> 63;
  _3 = acc + 8;
  _4 = *_3;
  _5 = _4 r>> 57;
  _6 = _2 + _5;
  _7 = acc + 16;
  _8 = *_7;
  _9 = _8 r>> 52;
  _10 = _6 + _9;
  _11 = acc + 24;
  _12 = *_11;
  _13 = _12 r>> 46;
  h64 = _10 + _13;
  if (0 != 0) goto <D.3031>; else goto <D.3032>;
  <D.3031>:
  i = 0;
  goto <D.2814>;
  <D.2813>:
  _14 = i * 8;
  _15 = acc + _14;
  _16 = *_15;
  h64 = XXH64_mergeRound (h64, _16);
  i = i + 1;
  <D.2814>:
  if (i <= 3) goto <D.2813>; else goto <D.2811>;
  <D.2811>:
  goto <D.3033>;
  <D.3032>:
  _17 = *acc;
  h64 = XXH64_mergeRound (h64, _17);
  _18 = acc + 8;
  _19 = *_18;
  h64 = XXH64_mergeRound (h64, _19);
  _20 = acc + 16;
  _21 = *_20;
  h64 = XXH64_mergeRound (h64, _21);
  _22 = acc + 24;
  _23 = *_22;
  h64 = XXH64_mergeRound (h64, _23);
  <D.3033>:
  D.3034 = h64;
  goto <D.3035>;
  <D.3035>:
  return D.3034;
}



;; Function XXH64_mergeRound (XXH64_mergeRound, funcdef_no=34, decl_uid=2781, cgraph_uid=35, symbol_order=34)

xxh_u64 XXH64_mergeRound (xxh_u64 acc, xxh_u64 val)
{
  xxh_u64 D.3036;

  val = XXH64_round (0, val);
  acc = acc ^ val;
  _1 = acc * 11400714785074694791;
  acc = _1 + 9650029242287828579;
  D.3036 = acc;
  goto <D.3037>;
  <D.3037>:
  return D.3036;
}



;; Function XXH64_finalize (XXH64_finalize, funcdef_no=39, decl_uid=2819, cgraph_uid=40, symbol_order=39)

__attribute__((pure))
xxh_u64 XXH64_finalize (xxh_u64 hash, const xxh_u8 * ptr, size_t len, XXH_alignment align)
{
  const xxh_u64 k1;
  xxh_u64 D.3046;
  long long unsigned int D.3045;
  long long unsigned int D.3044;

  if (ptr == 0B) goto <D.3038>; else goto <D.3039>;
  <D.3038>:
  if (len != 0) goto <D.3040>; else goto <D.3041>;
  <D.3040>:
  __builtin_unreachable ();
  <D.3041>:
  <D.3039>:
  len = len & 31;
  goto <D.2823>;
  <D.2824>:
  _1 = XXH_readLE64_align (ptr, align);
  k1 = XXH64_round (0, _1);
  ptr = ptr + 8;
  hash = hash ^ k1;
  _2 = hash r>> 37;
  _3 = _2 * 11400714785074694791;
  hash = _3 + 9650029242287828579;
  len = len + 18446744073709551608;
  <D.2823>:
  if (len > 7) goto <D.2824>; else goto <D.2822>;
  <D.2822>:
  if (len > 3) goto <D.3042>; else goto <D.3043>;
  <D.3042>:
  _4 = XXH_readLE32_align (ptr, align);
  _5 = (long long unsigned int) _4;
  D.3044 = _5 * 11400714785074694791;
  hash = D.3044 ^ hash;
  ptr = ptr + 4;
  _6 = hash r>> 41;
  _7 = _6 * 14029467366897019727;
  hash = _7 + 1609587929392839161;
  len = len + 18446744073709551612;
  <D.3043>:
  goto <D.2826>;
  <D.2827>:
  ptr.10_8 = ptr;
  ptr = ptr.10_8 + 1;
  _9 = *ptr.10_8;
  _10 = (long long unsigned int) _9;
  D.3045 = _10 * 2870177450012600261;
  hash = D.3045 ^ hash;
  _11 = hash r>> 53;
  hash = _11 * 11400714785074694791;
  len = len + 18446744073709551615;
  <D.2826>:
  if (len != 0) goto <D.2827>; else goto <D.2825>;
  <D.2825>:
  D.3046 = XXH64_avalanche (hash);
  goto <D.3047>;
  <D.3047>:
  return D.3046;
}



;; Function XXH64_avalanche (XXH64_avalanche, funcdef_no=35, decl_uid=2784, cgraph_uid=36, symbol_order=35)

xxh_u64 XXH64_avalanche (xxh_u64 hash)
{
  xxh_u64 D.3048;

  _1 = hash >> 33;
  hash = hash ^ _1;
  hash = hash * 14029467366897019727;
  _2 = hash >> 29;
  hash = hash ^ _2;
  hash = hash * 1609587929392839161;
  _3 = hash >> 32;
  hash = hash ^ _3;
  D.3048 = hash;
  goto <D.3049>;
  <D.3049>:
  return D.3048;
}



;; Function XXH64_createState (XXH64_createState, funcdef_no=42, decl_uid=2316, cgraph_uid=43, symbol_order=42)

__attribute__((malloc))
struct XXH64_state_t * XXH64_createState ()
{
  struct XXH64_state_t * D.3050;

  D.3050 = XXH_malloc (88);
  goto <D.3051>;
  <D.3051>:
  return D.3050;
}



;; Function XXH64_freeState (XXH64_freeState, funcdef_no=43, decl_uid=2318, cgraph_uid=44, symbol_order=43)

XXH_errorcode XXH64_freeState (struct XXH64_state_t * statePtr)
{
  XXH_errorcode D.3052;

  XXH_free (statePtr);
  D.3052 = 0;
  goto <D.3053>;
  <D.3053>:
  return D.3052;
}



;; Function XXH64_copyState (XXH64_copyState, funcdef_no=44, decl_uid=2321, cgraph_uid=45, symbol_order=44)

void XXH64_copyState (struct XXH64_state_t * dstState, const struct XXH64_state_t * srcState)
{
  XXH_memcpy (dstState, srcState, 88);
  return;
}



;; Function XXH64_reset (XXH64_reset, funcdef_no=45, decl_uid=2324, cgraph_uid=46, symbol_order=45)

XXH_errorcode XXH64_reset (struct XXH64_state_t * statePtr, XXH64_hash_t seed)
{
  XXH_errorcode D.3056;

  if (statePtr == 0B) goto <D.3054>; else goto <D.3055>;
  <D.3054>:
  __builtin_unreachable ();
  <D.3055>:
  memset (statePtr, 0, 88);
  _1 = &statePtr->acc;
  XXH64_initAccs (_1, seed);
  D.3056 = 0;
  goto <D.3057>;
  <D.3057>:
  return D.3056;
}



;; Function XXH64_update (XXH64_update, funcdef_no=46, decl_uid=2328, cgraph_uid=47, symbol_order=46)

XXH_errorcode XXH64_update (struct XXH64_state_t * state, const void * input, size_t len)
{
  const xxh_u8 * const bEnd;
  const xxh_u8 * xinput;
  XXH_errorcode D.3062;

  if (input == 0B) goto <D.3058>; else goto <D.3059>;
  <D.3058>:
  if (len != 0) goto <D.3060>; else goto <D.3061>;
  <D.3060>:
  __builtin_unreachable ();
  <D.3061>:
  D.3062 = 0;
  // predicted unlikely by early return (on trees) predictor.
  goto <D.3075>;
  <D.3059>:
  _1 = state->total_len;
  _2 = len + _1;
  state->total_len = _2;
  _3 = state->bufferedSize;
  if (_3 > 32) goto <D.3063>; else goto <D.3064>;
  <D.3063>:
  __builtin_unreachable ();
  <D.3064>:
  _4 = state->bufferedSize;
  _5 = (long unsigned int) _4;
  _6 = 32 - _5;
  if (len < _6) goto <D.3065>; else goto <D.3066>;
  <D.3065>:
  _7 = &state->buffer;
  _8 = state->bufferedSize;
  _9 = (sizetype) _8;
  _10 = _7 + _9;
  XXH_memcpy (_10, input, len);
  _11 = state->bufferedSize;
  _12 = (unsigned int) len;
  _13 = _11 + _12;
  state->bufferedSize = _13;
  D.3062 = 0;
  // predicted unlikely by early return (on trees) predictor.
  goto <D.3075>;
  <D.3066>:
  xinput = input;
  bEnd = xinput + len;
  _14 = state->bufferedSize;
  if (_14 != 0) goto <D.3067>; else goto <D.3068>;
  <D.3067>:
  _15 = state->bufferedSize;
  _16 = (long unsigned int) _15;
  _17 = 32 - _16;
  _18 = &state->buffer;
  _19 = state->bufferedSize;
  _20 = (sizetype) _19;
  _21 = _18 + _20;
  XXH_memcpy (_21, xinput, _17);
  _22 = state->bufferedSize;
  _23 = (long unsigned int) _22;
  _24 = 32 - _23;
  xinput = xinput + _24;
  _25 = &state->buffer;
  _26 = &state->acc;
  XXH64_consumeLong (_26, _25, 32, 0);
  state->bufferedSize = 0;
  <D.3068>:
  if (xinput > bEnd) goto <D.3069>; else goto <D.3070>;
  <D.3069>:
  __builtin_unreachable ();
  <D.3070>:
  _27 = bEnd - xinput;
  _28 = (long unsigned int) _27;
  if (_28 > 31) goto <D.3071>; else goto <D.3072>;
  <D.3071>:
  _29 = bEnd - xinput;
  _30 = (long unsigned int) _29;
  _31 = &state->acc;
  xinput = XXH64_consumeLong (_31, xinput, _30, 1);
  <D.3072>:
  if (xinput < bEnd) goto <D.3073>; else goto <D.3074>;
  <D.3073>:
  _32 = bEnd - xinput;
  _33 = (long unsigned int) _32;
  _34 = &state->buffer;
  XXH_memcpy (_34, xinput, _33);
  _35 = bEnd - xinput;
  _36 = (unsigned int) _35;
  state->bufferedSize = _36;
  <D.3074>:
  D.3062 = 0;
  goto <D.3075>;
  <D.3075>:
  return D.3062;
}



;; Function XXH64_digest (XXH64_digest, funcdef_no=47, decl_uid=2330, cgraph_uid=48, symbol_order=47)

__attribute__((pure))
XXH64_hash_t XXH64_digest (const struct XXH64_state_t * state)
{
  xxh_u64 h64;
  XXH64_hash_t D.3079;

  _1 = state->total_len;
  if (_1 > 31) goto <D.3076>; else goto <D.3077>;
  <D.3076>:
  _2 = &state->acc;
  h64 = XXH64_mergeAccs (_2);
  goto <D.3078>;
  <D.3077>:
  _3 = state->acc[2];
  h64 = _3 + 2870177450012600261;
  <D.3078>:
  _4 = state->total_len;
  h64 = h64 + _4;
  _5 = state->total_len;
  _6 = &state->buffer;
  D.3079 = XXH64_finalize (h64, _6, _5, 0);
  goto <D.3080>;
  <D.3080>:
  return D.3079;
}



;; Function XXH64_canonicalFromHash (XXH64_canonicalFromHash, funcdef_no=48, decl_uid=2336, cgraph_uid=49, symbol_order=48)

void XXH64_canonicalFromHash (struct XXH64_canonical_t * dst, XXH64_hash_t hash)
{
  if (1 != 0) goto <D.3081>; else goto <D.3082>;
  <D.3081>:
  hash.11_1 = hash;
  _2 = __builtin_bswap64 (hash.11_1);
  hash = _2;
  <D.3082>:
  XXH_memcpy (dst, &hash, 8);
  return;
}



;; Function XXH64_hashFromCanonical (XXH64_hashFromCanonical, funcdef_no=49, decl_uid=2338, cgraph_uid=50, symbol_order=49)

__attribute__((pure))
XXH64_hash_t XXH64_hashFromCanonical (const struct XXH64_canonical_t * src)
{
  XXH64_hash_t D.3083;

  D.3083 = XXH_readBE64 (src);
  goto <D.3084>;
  <D.3084>:
  return D.3083;
}



;; Function XXH_readBE64 (XXH_readBE64, funcdef_no=31, decl_uid=2769, cgraph_uid=32, symbol_order=31)

xxh_u64 XXH_readBE64 (const void * ptr)
{
  xxh_u64 D.3085;

  _1 = XXH_read64 (ptr);
  D.3085 = __builtin_bswap64 (_1);
  goto <D.3086>;
  <D.3086>:
  return D.3085;
}


