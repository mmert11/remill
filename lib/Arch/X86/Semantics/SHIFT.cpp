/*
 * Copyright (c) 2017 Trail of Bits, Inc.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

namespace {

using FlagT = decltype(BUndefined());

ALWAYS_INLINE static FlagT AsFlag(bool b) {
  return static_cast<FlagT>(b);
}

template <typename D, typename S1, typename S2>
DEF_SEM(SHR, D dst, S1 src1, S2 src2) {
  auto val = Read(src1);
  auto shift = Read(src2);

  auto long_mask = Literal<S1>(0x3F);
  auto short_mask = Literal<S1>(0x1F);
  auto op_size = BitSizeOf(src1);

  auto shift_mask = Select(UCmpEq(op_size, 64), long_mask, short_mask);
  auto masked_shift = UAnd(shift, shift_mask);

  auto is_zero = UCmpEq(masked_shift, 0);
  auto is_one = UCmpEq(masked_shift, 1);
  auto is_lt = UCmpLt(masked_shift, op_size);

  auto shift_m1 = Select(is_zero, Literal<S1>(0), USub(masked_shift, 1));
  auto res = UShr(val, shift_m1);

  auto val_one = UShr(val, 1);
  auto val_lt = UShr(res, 1);

  auto new_val =
      Select(is_zero, val,
             Select(is_lt, Select(is_one, val_one, val_lt), Literal<S1>(0)));

  auto new_cf = Select(is_zero, Read(FLAG_CF),
                       Select(is_lt,
                              Select(is_one, AsFlag(UCmpEq(UAnd(val, 1), 1)),
                                     AsFlag(UCmpEq(UAnd(res, 1), 1))),
                              BUndefined()));

  auto new_of = Select(is_zero, Read(FLAG_OF),
                       Select(is_one, AsFlag(SignFlag(val)), BUndefined()));

  WriteZExt(dst, new_val);

  Write(FLAG_PF, Select(is_zero, Read(FLAG_PF), AsFlag(ParityFlag(new_val))));

  Write(FLAG_AF, Select(is_zero, Read(FLAG_AF), BUndefined()));

  Write(FLAG_ZF, Select(is_zero, Read(FLAG_ZF), AsFlag(ZeroFlag(new_val))));

  Write(FLAG_SF, Select(is_zero, Read(FLAG_SF), AsFlag(false)));

  Write(FLAG_CF, new_cf);
  Write(FLAG_OF, new_of);

  return memory;
}

template <typename D, typename S1, typename S2>
DEF_SEM(SAR, D dst, S1 src1, S2 src2) {
  auto uval = Read(src1);
  auto shift = Read(src2);
  auto val = Signed(uval);
  auto op_size = BitSizeOf(src1);
  auto shift_mask =
      Select(UCmpEq(op_size, 64), Literal<S1>(0x3F), Literal<S1>(0x1F));
  auto masked_shift = UAnd(shift, shift_mask);

  auto is_zero = UCmpEq(masked_shift, 0);
  auto is_one = UCmpEq(masked_shift, 1);
  auto is_lt = UCmpLt(masked_shift, op_size);
  auto one = SLiteral<S1>(1);
  auto shift_m1 =
      Select(is_zero, Literal<S1>(0), USub(masked_shift, Literal<S1>(1)));
  auto res = SShr(val, Signed(shift_m1));
  auto shifted = Unsigned(SShr(res, one));
  auto saturated = Select(SignFlag(val), Maximize(uval), Literal<S1>(0));
  auto new_val = Select(is_zero, uval, Select(is_lt, shifted, saturated));

  auto shifted_cf = AsFlag(SCmpEq(SAnd(res, one), one));
  auto new_cf =
      Select(is_zero, Read(FLAG_CF), Select(is_lt, shifted_cf, BUndefined()));
  auto new_of = Select(is_zero, Read(FLAG_OF),
                       Select(is_one, AsFlag(false), BUndefined()));

  WriteZExt(dst, new_val);
  Write(FLAG_CF, new_cf);
  Write(FLAG_PF, Select(is_zero, Read(FLAG_PF), AsFlag(ParityFlag(new_val))));
  Write(FLAG_AF, Select(is_zero, Read(FLAG_AF), BUndefined()));
  Write(FLAG_ZF, Select(is_zero, Read(FLAG_ZF), AsFlag(ZeroFlag(new_val))));
  Write(FLAG_SF, Select(is_zero, Read(FLAG_SF), AsFlag(SignFlag(new_val))));
  Write(FLAG_OF, new_of);
  return memory;
}

template <typename D, typename S1, typename S2>
DEF_SEM(SHL, D dst, S1 src1, S2 src2) {
  auto val = Read(src1);
  auto shift = Read(src2);

  auto long_mask = Literal<S1>(0x3F);
  auto short_mask = Literal<S1>(0x1F);
  auto op_size = BitSizeOf(src1);
  auto shift_mask = Select(UCmpEq(op_size, 64), long_mask, short_mask);
  auto masked_shift = UAnd(shift, shift_mask);

  auto is_zero = UCmpEq(masked_shift, 0);
  auto is_one = UCmpEq(masked_shift, 1);
  auto is_lt = UCmpLt(masked_shift, op_size);

  auto shift_m1 = Select(is_zero, Literal<S1>(0), USub(masked_shift, 1));

  auto res1 = UShl(val, 1);
  auto resn = UShl(val, shift_m1);

  auto new_val = Select(
      is_zero, val,
      Select(is_lt, Select(is_one, res1, UShl(resn, 1)), Literal<S1>(0)));

  auto new_cf = Select(
      is_zero, Read(FLAG_CF),
      Select(is_lt,
             Select(is_one, AsFlag(SignFlag(val)), AsFlag(SignFlag(resn))),
             BUndefined()));

  auto new_of =
      Select(is_zero, Read(FLAG_OF),
             Select(is_one, AsFlag(BXor(SignFlag(val), SignFlag(res1))),
                    BUndefined()));

  WriteZExt(dst, new_val);

  Write(FLAG_CF, new_cf);
  Write(FLAG_PF, Select(is_zero, Read(FLAG_PF), AsFlag(ParityFlag(new_val))));
  Write(FLAG_AF, Select(is_zero, Read(FLAG_AF), BUndefined()));
  Write(FLAG_ZF, Select(is_zero, Read(FLAG_ZF), AsFlag(ZeroFlag(new_val))));
  Write(FLAG_SF, Select(is_zero, Read(FLAG_SF), AsFlag(SignFlag(new_val))));
  Write(FLAG_OF, new_of);

  return memory;
}

template <typename D, typename S1, typename S2>
DEF_SEM(SHLX, D dst, S1 src1, S2 src2) {
  auto val = Read(src1);
  auto shift = ZExtTo<S1>(TruncTo<uint8_t>(Read(src2)));
  auto long_mask = Literal<S1>(0x3F);
  auto short_mask = Literal<S1>(0x1F);
  auto op_size = BitSizeOf(src1);
  auto shift_mask = Select(UCmpEq(op_size, 64), long_mask, short_mask);
  auto masked_shift = UAnd(shift, shift_mask);
  WriteZExt(dst, UShl(val, masked_shift));
  return memory;
}
}  // namespace

DEF_ISEL(SHR_MEMb_IMMb) = SHR<M8W, M8, I8>;
DEF_ISEL(SHR_GPR8_IMMb) = SHR<R8W, R8, I8>;
DEF_ISEL_MnW_Mn_In(SHR_MEMv_IMMb, SHR);
DEF_ISEL_RnW_Rn_In(SHR_GPRv_IMMb, SHR);
DEF_ISEL(SHR_MEMb_ONE) = SHR<M8W, M8, I8>;
DEF_ISEL(SHR_GPR8_ONE) = SHR<R8W, R8, I8>;
DEF_ISEL_MnW_Mn_In(SHR_MEMv_ONE, SHR);
DEF_ISEL_RnW_Rn_In(SHR_GPRv_ONE, SHR);
DEF_ISEL(SHR_MEMb_CL) = SHR<M8W, M8, R8>;
DEF_ISEL(SHR_GPR8_CL) = SHR<R8W, R8, R8>;
DEF_ISEL_MnW_Mn_Rn(SHR_MEMv_CL, SHR);
DEF_ISEL_RnW_Rn_Rn(SHR_GPRv_CL, SHR);

DEF_ISEL(SAR_MEMb_IMMb) = SAR<M8W, M8, I8>;
DEF_ISEL(SAR_GPR8_IMMb) = SAR<R8W, R8, I8>;
DEF_ISEL_MnW_Mn_In(SAR_MEMv_IMMb, SAR);
DEF_ISEL_RnW_Rn_In(SAR_GPRv_IMMb, SAR);
DEF_ISEL(SAR_MEMb_ONE) = SAR<M8W, M8, I8>;
DEF_ISEL(SAR_GPR8_ONE) = SAR<R8W, R8, I8>;
DEF_ISEL_MnW_Mn_In(SAR_MEMv_ONE, SAR);
DEF_ISEL_RnW_Rn_In(SAR_GPRv_ONE, SAR);
DEF_ISEL(SAR_MEMb_CL) = SAR<M8W, M8, R8>;
DEF_ISEL(SAR_GPR8_CL) = SAR<R8W, R8, R8>;
DEF_ISEL_MnW_Mn_Rn(SAR_MEMv_CL, SAR);
DEF_ISEL_RnW_Rn_Rn(SAR_GPRv_CL, SAR);

DEF_ISEL(SHL_MEMb_IMMb_C0r4) = SHL<M8W, M8, I8>;
DEF_ISEL(SHL_GPR8_IMMb_C0r4) = SHL<R8W, R8, I8>;
DEF_ISEL(SHL_MEMb_IMMb_C0r6) = SHL<M8W, M8, I8>;
DEF_ISEL(SHL_GPR8_IMMb_C0r6) = SHL<R8W, R8, I8>;
DEF_ISEL_MnW_Mn_In(SHL_MEMv_IMMb_C1r4, SHL);
DEF_ISEL_RnW_Rn_In(SHL_GPRv_IMMb_C1r4, SHL);
DEF_ISEL_MnW_Mn_In(SHL_MEMv_IMMb_C1r6, SHL);
DEF_ISEL_RnW_Rn_In(SHL_GPRv_IMMb_C1r6, SHL);
DEF_ISEL(SHL_MEMb_ONE_D0r4) = SHL<M8W, M8, I8>;
DEF_ISEL(SHL_GPR8_ONE_D0r4) = SHL<R8W, R8, I8>;
DEF_ISEL(SHL_MEMb_ONE_D0r6) = SHL<M8W, M8, I8>;
DEF_ISEL(SHL_GPR8_ONE_D0r6) = SHL<R8W, R8, I8>;
DEF_ISEL_MnW_Mn_In(SHL_MEMv_ONE_D1r6, SHL);
DEF_ISEL_RnW_Rn_In(SHL_GPRv_ONE_D1r6, SHL);
DEF_ISEL_MnW_Mn_In(SHL_MEMv_ONE_D1r4, SHL);
DEF_ISEL_RnW_Rn_In(SHL_GPRv_ONE_D1r4, SHL);
DEF_ISEL(SHL_MEMb_CL_D2r4) = SHL<M8W, M8, R8>;
DEF_ISEL(SHL_GPR8_CL_D2r4) = SHL<R8W, R8, R8>;
DEF_ISEL(SHL_MEMb_CL_D2r6) = SHL<M8W, M8, R8>;
DEF_ISEL(SHL_GPR8_CL_D2r6) = SHL<R8W, R8, R8>;
DEF_ISEL_MnW_Mn_Rn(SHL_MEMv_CL_D3r4, SHL);
DEF_ISEL_RnW_Rn_Rn(SHL_GPRv_CL_D3r4, SHL);
DEF_ISEL_MnW_Mn_Rn(SHL_MEMv_CL_D3r6, SHL);
DEF_ISEL_RnW_Rn_Rn(SHL_GPRv_CL_D3r6, SHL);

DEF_ISEL(SHLX_GPR32d_MEMd_GPR32d) = SHLX<R32W, M32, R32>;
DEF_ISEL(SHLX_GPR32d_GPR32d_GPR32d) = SHLX<R32W, R32, R32>;
DEF_ISEL(SHLX_VGPR32d_MEMd_VGPR32d) = SHLX<R32W, M32, R32>;
DEF_ISEL(SHLX_VGPR32d_VGPR32d_VGPR32d) = SHLX<R32W, R32, R32>;
IF_64BIT(DEF_ISEL(SHLX_GPR64q_MEMq_GPR64q) = SHLX<R64W, M64, R64>;)
IF_64BIT(DEF_ISEL(SHLX_GPR64q_GPR64q_GPR64q) = SHLX<R64W, R64, R64>;)
IF_64BIT(DEF_ISEL(SHLX_VGPR64q_MEMq_VGPR64q) = SHLX<R64W, M64, R64>;)
IF_64BIT(DEF_ISEL(SHLX_VGPR64q_VGPR64q_VGPR64q) = SHLX<R64W, R64, R64>;)

namespace {

template <typename D, typename S1, typename S2, typename S3>
DEF_SEM(SHRD, D dst, S1 src1, S2 src2, S3 src3) {
  auto val1 = Read(src1);
  auto val2 = Read(src2);
  auto shift = Read(src3);
  auto op_size = BitSizeOf(src1);
  auto shift_mask =
      Select(UCmpEq(op_size, 64), Literal<S1>(0x3F), Literal<S1>(0x1F));
  auto masked_shift = UAnd(shift, shift_mask);
  auto is_zero = UCmpEq(masked_shift, 0);
  auto is_one = UCmpEq(masked_shift, Literal<S1>(1));
  auto out_of_range = UCmpLt(op_size, masked_shift);
  auto valid = BAnd(BNot(is_zero), BNot(out_of_range));
  auto safe_shift = Select(is_zero, Literal<S1>(1), masked_shift);

  auto wide = UOr(UShl(ZExt(val2), ZExt(op_size)), ZExt(val1));
  auto res = Trunc(UShr(wide, ZExt(safe_shift)));
  auto new_cf = AsFlag(
      UCmpEq(UAnd(UShr(val1, USub(safe_shift, Literal<S1>(1))), Literal<S1>(1)),
             Literal<S1>(1)));
  auto new_of = AsFlag(BXor(SignFlag(val1), SignFlag(res)));

  WriteZExt(dst, Select(valid, res, val1));
  Write(FLAG_CF, Select(is_zero, Read(FLAG_CF),
                        Select(out_of_range, BUndefined(), new_cf)));
  Write(FLAG_PF,
        Select(is_zero, Read(FLAG_PF),
               Select(out_of_range, BUndefined(), AsFlag(ParityFlag(res)))));
  Write(FLAG_AF, Select(is_zero, Read(FLAG_AF), BUndefined()));
  Write(FLAG_ZF,
        Select(is_zero, Read(FLAG_ZF),
               Select(out_of_range, BUndefined(), AsFlag(ZeroFlag(res)))));
  Write(FLAG_SF,
        Select(is_zero, Read(FLAG_SF),
               Select(out_of_range, BUndefined(), AsFlag(SignFlag(res)))));
  Write(FLAG_OF, Select(is_zero, Read(FLAG_OF),
                        Select(out_of_range, BUndefined(),
                               Select(is_one, new_of, BUndefined()))));
  return memory;
}

}  // namespace

DEF_ISEL_MnW_Mn_Rn_In(SHRD_MEMv_GPRv_IMMb, SHRD);
DEF_ISEL_RnW_Rn_Rn_In(SHRD_GPRv_GPRv_IMMb, SHRD);
DEF_ISEL_MnW_Mn_Rn_Rn(SHRD_MEMv_GPRv_CL, SHRD);
DEF_ISEL_RnW_Rn_Rn_Rn(SHRD_GPRv_GPRv_CL, SHRD);

namespace {

template <typename D, typename S1, typename S2, typename S3>
DEF_SEM(SHLD, D dst, S1 src1, S2 src2, S3 src3) {
  auto val1 = Read(src1);
  auto val2 = Read(src2);
  auto shift = Read(src3);
  auto op_size = BitSizeOf(src1);
  auto shift_mask =
      Select(UCmpEq(op_size, 64), Literal<S1>(0x3F), Literal<S1>(0x1F));
  auto masked_shift = UAnd(shift, shift_mask);
  auto is_zero = UCmpEq(masked_shift, 0);
  auto is_one = UCmpEq(masked_shift, Literal<S1>(1));
  auto out_of_range = UCmpLt(op_size, masked_shift);
  auto valid = BAnd(BNot(is_zero), BNot(out_of_range));
  auto safe_shift = Select(is_zero, Literal<S1>(1), masked_shift);

  auto wide = UOr(UShl(ZExt(val1), ZExt(op_size)), ZExt(val2));
  auto res = Trunc(UShr(UShl(wide, ZExt(safe_shift)), ZExt(op_size)));
  auto cf_shift = USub(op_size, Select(out_of_range, op_size, safe_shift));
  auto new_cf = AsFlag(
      UCmpEq(UAnd(UShr(val1, cf_shift), Literal<S1>(1)), Literal<S1>(1)));
  auto new_of = AsFlag(BXor(SignFlag(val1), SignFlag(res)));

  WriteZExt(dst, Select(valid, res, val1));
  Write(FLAG_CF, Select(is_zero, Read(FLAG_CF),
                        Select(out_of_range, BUndefined(), new_cf)));
  Write(FLAG_PF,
        Select(is_zero, Read(FLAG_PF),
               Select(out_of_range, BUndefined(), AsFlag(ParityFlag(res)))));
  Write(FLAG_AF, Select(is_zero, Read(FLAG_AF), BUndefined()));
  Write(FLAG_ZF,
        Select(is_zero, Read(FLAG_ZF),
               Select(out_of_range, BUndefined(), AsFlag(ZeroFlag(res)))));
  Write(FLAG_SF,
        Select(is_zero, Read(FLAG_SF),
               Select(out_of_range, BUndefined(), AsFlag(SignFlag(res)))));
  Write(FLAG_OF, Select(is_zero, Read(FLAG_OF),
                        Select(out_of_range, BUndefined(),
                               Select(is_one, new_of, BUndefined()))));
  return memory;
}

}  // namespace

DEF_ISEL_MnW_Mn_Rn_In(SHLD_MEMv_GPRv_IMMb, SHLD);
DEF_ISEL_RnW_Rn_Rn_In(SHLD_GPRv_GPRv_IMMb, SHLD);
DEF_ISEL_MnW_Mn_Rn_Rn(SHLD_MEMv_GPRv_CL, SHLD);
DEF_ISEL_RnW_Rn_Rn_Rn(SHLD_GPRv_GPRv_CL, SHLD);

namespace {

template <typename D>
DEF_SEM(PSLLDQ, D dst, V128 src1, I8 src2) {
  auto src_vec = UReadV128(src1);
  auto dst_vec = UClearV128(UReadV128(dst));
  auto shift = Read(src2);
  auto in_range = UCmpLt(shift, 16_u8);
  auto safe_shift = Select(in_range, UMul(shift, 8_u8), 0_u8);
  auto shifted = UShl(UExtractV128(src_vec, 0), UInt128(safe_shift));
  dst_vec.elems[0] = Select(in_range, shifted, 0_u128);
  UWriteV128(dst, dst_vec);
  return memory;
}

#if HAS_FEATURE_AVX
template <typename D>
DEF_SEM(VPSLLDQ, D dst, V256 src1, I8 src2) {
  auto src_vec = UReadV128(src1);
  auto dst_vec = UClearV128(UReadV128(dst));
  auto shift = Read(src2);
  auto in_range = UCmpLt(shift, 16_u8);
  auto safe_shift = Select(in_range, UMul(shift, 8_u8), 0_u8);
  auto shift128 = UInt128(safe_shift);
  dst_vec.elems[0] =
      Select(in_range, UShl(UExtractV128(src_vec, 0), shift128), 0_u128);
  dst_vec.elems[1] =
      Select(in_range, UShl(UExtractV128(src_vec, 1), shift128), 0_u128);
  UWriteV128(dst, dst_vec);
  return memory;
}
#endif  // HAS_FEATURE_AVX

}  // namespace

DEF_ISEL(PSLLDQ_XMMdq_IMMb) = PSLLDQ<V128W>;
IF_AVX(DEF_ISEL(VPSLLDQ_XMMdq_XMMdq_IMMb) = PSLLDQ<VV128W>;)
IF_AVX(DEF_ISEL(VPSLLDQ_YMMqq_YMMqq_IMMb) = VPSLLDQ<VV256W>;)

/*
3749 VPSLLDQ VPSLLDQ_XMMu8_XMMu8_IMM8_AVX512 AVX512 AVX512EVEX AVX512BW_128 ATTRIBUTES:
3750 VPSLLDQ VPSLLDQ_XMMu8_MEMu8_IMM8_AVX512 AVX512 AVX512EVEX AVX512BW_128 ATTRIBUTES: DISP8_FULLMEM
3751 VPSLLDQ VPSLLDQ_YMMu8_YMMu8_IMM8_AVX512 AVX512 AVX512EVEX AVX512BW_256 ATTRIBUTES:
3752 VPSLLDQ VPSLLDQ_YMMu8_MEMu8_IMM8_AVX512 AVX512 AVX512EVEX AVX512BW_256 ATTRIBUTES: DISP8_FULLMEM
3753 VPSLLDQ VPSLLDQ_ZMMu8_ZMMu8_IMM8_AVX512 AVX512 AVX512EVEX AVX512BW_512 ATTRIBUTES:
3754 VPSLLDQ VPSLLDQ_ZMMu8_MEMu8_IMM8_AVX512 AVX512 AVX512EVEX AVX512BW_512 ATTRIBUTES: DISP8_FULLMEM
 */
