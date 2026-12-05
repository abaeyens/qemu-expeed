/*
 * MIPU register fields
 *
 * The register field definitions the emulator models use.
 *
 * Copyright (c) 2026 Arne Baeyens
 *
 * This work is licensed under the terms of the GNU GPL, version 2 or later.
 * See the COPYING file in the top-level directory.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef MIPU_REGS_H
#define MIPU_REGS_H

#include <stdint.h>

static inline uint32_t mipu_regs_get(const uint32_t *regs, unsigned reg, unsigned shift, unsigned bits)
{
    return (uint32_t)((regs[reg / 4] >> shift) & ((1ull << bits) - 1));
}

static inline int32_t mipu_regs_gets(const uint32_t *regs, unsigned reg, unsigned shift, unsigned bits)
{
    uint32_t v = mipu_regs_get(regs, reg, shift, bits);
    return (v >> (bits - 1)) & 1 ? (int32_t)(v - (1ull << bits)) : (int32_t)v;
}

/* entry i of a u16 table starting at register reg, two per register, low half first */
static inline uint16_t mipu_regs_table(const uint32_t *regs, unsigned reg, unsigned i)
{
    return (uint16_t)(regs[reg / 4 + i / 2] >> ((i & 1) * 16));
}

#define MIPU_GET(regs, F)  mipu_regs_get(regs, MIPU_##F##_REG, MIPU_##F##_SHIFT, MIPU_##F##_BITS)
#define MIPU_GETS(regs, F) mipu_regs_gets(regs, MIPU_##F##_REG, MIPU_##F##_SHIFT, MIPU_##F##_BITS)
#define MIPU_GETI(regs, F, i)                                                                                     \
    mipu_regs_get(regs, MIPU_##F##_REG + (i) * MIPU_##F##_STRIDE, MIPU_##F##_SHIFT, MIPU_##F##_BITS)
#define MIPU_TABLE(regs, F, i) mipu_regs_table(regs, MIPU_##F##_REG, i)

/* CH_CTRL: Channel Control; 3 resets the channel, which also ends a running stream, other values not seen */
#define MIPU_CH_CTRL_REG   0x0
#define MIPU_CH_CTRL_SHIFT 0
#define MIPU_CH_CTRL_BITS  32
/* START: Start; 1 starts the job */
#define MIPU_START_REG   0x8
#define MIPU_START_SHIFT 0
#define MIPU_START_BITS  1
/* STOP: Stop; 1 stops a running stream after the current frame */
#define MIPU_STOP_REG   0xc
#define MIPU_STOP_SHIFT 0
#define MIPU_STOP_BITS  1
/* PRE_START: Pre-Start; role unknown, except that the firmware writes 1 here just before START, ! NOT MODELED ! */
#define MIPU_PRE_START_REG   0x10
#define MIPU_PRE_START_SHIFT 0
#define MIPU_PRE_START_BITS  1
/* STATUS: Status; bits 0 and 1 job ended, bit 12 finished a stream frame, write 1 to clear */
#define MIPU_STATUS_REG   0x24
#define MIPU_STATUS_SHIFT 0
#define MIPU_STATUS_BITS  32
/* FRAME_W: Frame Width; pixels per row of the whole input frame */
#define MIPU_FRAME_W_REG   0x48
#define MIPU_FRAME_W_SHIFT 16
#define MIPU_FRAME_W_BITS  16
/* FRAME_H: Frame Height; rows of the whole input frame */
#define MIPU_FRAME_H_REG   0x48
#define MIPU_FRAME_H_SHIFT 0
#define MIPU_FRAME_H_BITS  16
/* RUN: Run; 0 halts a running stream at the next frame end */
#define MIPU_RUN_REG   0x84
#define MIPU_RUN_SHIFT 0
#define MIPU_RUN_BITS  32
/* IN_MODE: Input Mode; 3 on every stream job seen, 1 or 0 on one-shots; bit 1 assumed to be the stream bit */
#define MIPU_IN_MODE_REG   0xa0
#define MIPU_IN_MODE_SHIFT 0
#define MIPU_IN_MODE_BITS  2
/* RAW_FMT: Raw Format; 0 = 6-bit DPCM, 1 = packed 14-bit, 2 = packed 12-bit */
#define MIPU_RAW_FMT_REG   0x300
#define MIPU_RAW_FMT_SHIFT 0
#define MIPU_RAW_FMT_BITS  8
/* RAW_PITCH: Raw Pitch; bytes per input row (for DPCM the uncompressed 12-bit budget) */
#define MIPU_RAW_PITCH_REG   0x30c
#define MIPU_RAW_PITCH_SHIFT 0
#define MIPU_RAW_PITCH_BITS  16
/* RAW_ADDR0: Raw Address 0; input ring entry 0 of 4 */
#define MIPU_RAW_ADDR0_REG   0x310
#define MIPU_RAW_ADDR0_SHIFT 0
#define MIPU_RAW_ADDR0_BITS  32
/* RAW_ADDR1: Raw Address 1; input ring entry 1 of 4 */
#define MIPU_RAW_ADDR1_REG   0x314
#define MIPU_RAW_ADDR1_SHIFT 0
#define MIPU_RAW_ADDR1_BITS  32
/* RAW_ADDR2: Raw Address 2; input ring entry 2 of 4, ! NOT MODELED ! */
#define MIPU_RAW_ADDR2_REG   0x318
#define MIPU_RAW_ADDR2_SHIFT 0
#define MIPU_RAW_ADDR2_BITS  32
/* RAW_ADDR3: Raw Address 3; input ring entry 3 of 4, ! NOT MODELED ! */
#define MIPU_RAW_ADDR3_REG   0x31c
#define MIPU_RAW_ADDR3_SHIFT 0
#define MIPU_RAW_ADDR3_BITS  32
/* RAWOUT_CTL: Raw Output Control; whether to write the raw frame out */
#define MIPU_RAWOUT_CTL_REG   0x3e8
#define MIPU_RAWOUT_CTL_SHIFT 0
#define MIPU_RAWOUT_CTL_BITS  1
/* RAWOUT_ADDR: Raw Output Address; where the processed raw frame goes */
#define MIPU_RAWOUT_ADDR_REG   0x3ec
#define MIPU_RAWOUT_ADDR_SHIFT 0
#define MIPU_RAWOUT_ADDR_BITS  32
/* RAWOUT_PITCH: Raw Output Pitch; bytes per output row */
#define MIPU_RAWOUT_PITCH_REG   0x3f0
#define MIPU_RAWOUT_PITCH_SHIFT 0
#define MIPU_RAWOUT_PITCH_BITS  16
/* CROP_Y0: Crop Y offset; first input row to develop */
#define MIPU_CROP_Y0_REG   0x400
#define MIPU_CROP_Y0_SHIFT 16
#define MIPU_CROP_Y0_BITS  16
/* CROP_H: Crop Height; number of rows to develop */
#define MIPU_CROP_H_REG   0x400
#define MIPU_CROP_H_SHIFT 0
#define MIPU_CROP_H_BITS  16
/* CROP_W: Crop Width; number of columns to develop */
#define MIPU_CROP_W_REG   0x40c
#define MIPU_CROP_W_SHIFT 16
#define MIPU_CROP_W_BITS  16
/* CROP_X0: Crop X offset; first input column to develop */
#define MIPU_CROP_X0_REG   0x40c
#define MIPU_CROP_X0_SHIFT 0
#define MIPU_CROP_X0_BITS  16
/* OUT_Y_ADDR0: Output Y Address 0; output luma plane ring entry 0 of 4 */
#define MIPU_OUT_Y_ADDR0_REG   0x488
#define MIPU_OUT_Y_ADDR0_SHIFT 0
#define MIPU_OUT_Y_ADDR0_BITS  32
/* OUT_Y_ADDR1: Output Y Address 1; output luma plane ring entry 1 of 4 */
#define MIPU_OUT_Y_ADDR1_REG   0x48c
#define MIPU_OUT_Y_ADDR1_SHIFT 0
#define MIPU_OUT_Y_ADDR1_BITS  32
/* OUT_Y_ADDR2: Output Y Address 2; output luma plane ring entry 2 of 4 */
#define MIPU_OUT_Y_ADDR2_REG   0x490
#define MIPU_OUT_Y_ADDR2_SHIFT 0
#define MIPU_OUT_Y_ADDR2_BITS  32
/* OUT_Y_ADDR3: Output Y Address 3; output luma plane ring entry 3 of 4 */
#define MIPU_OUT_Y_ADDR3_REG   0x494
#define MIPU_OUT_Y_ADDR3_SHIFT 0
#define MIPU_OUT_Y_ADDR3_BITS  32
/* OUT_C_ADDR0: Output C Address 0; output interleaved CbCr plane ring entry 0 of 4 */
#define MIPU_OUT_C_ADDR0_REG   0x498
#define MIPU_OUT_C_ADDR0_SHIFT 0
#define MIPU_OUT_C_ADDR0_BITS  32
/* OUT_C_ADDR1: Output C Address 1; output interleaved CbCr plane ring entry 1 of 4 */
#define MIPU_OUT_C_ADDR1_REG   0x49c
#define MIPU_OUT_C_ADDR1_SHIFT 0
#define MIPU_OUT_C_ADDR1_BITS  32
/* OUT_C_ADDR2: Output C Address 2; output interleaved CbCr plane ring entry 2 of 4 */
#define MIPU_OUT_C_ADDR2_REG   0x4a0
#define MIPU_OUT_C_ADDR2_SHIFT 0
#define MIPU_OUT_C_ADDR2_BITS  32
/* OUT_C_ADDR3: Output C Address 3; output interleaved CbCr plane ring entry 3 of 4 */
#define MIPU_OUT_C_ADDR3_REG   0x4a4
#define MIPU_OUT_C_ADDR3_SHIFT 0
#define MIPU_OUT_C_ADDR3_BITS  32
/* OUT_PITCH: Output Pitch; number of bytes per row of both output planes */
#define MIPU_OUT_PITCH_REG   0x4c8
#define MIPU_OUT_PITCH_SHIFT 0
#define MIPU_OUT_PITCH_BITS  16
/* SLOTA_W7: Slot 0xA Word 7; role unknown, but if == 0x200 it marks the drain job that stops a stream */
#define MIPU_SLOTA_W7_REG   0x67c
#define MIPU_SLOTA_W7_SHIFT 0
#define MIPU_SLOTA_W7_BITS  16
/* RGGB_GAIN_R: sensel gain, red; 1/256 units (Q8) */
#define MIPU_RGGB_GAIN_R_REG   0x708
#define MIPU_RGGB_GAIN_R_SHIFT 16
#define MIPU_RGGB_GAIN_R_BITS  16
/* RGGB_GAIN_GR: sensel gain, green on red rows; as RGGB_GAIN_R */
#define MIPU_RGGB_GAIN_GR_REG   0x708
#define MIPU_RGGB_GAIN_GR_SHIFT 0
#define MIPU_RGGB_GAIN_GR_BITS  16
/* RGGB_GAIN_GB: sensel gain, green on blue rows; as RGGB_GAIN_R */
#define MIPU_RGGB_GAIN_GB_REG   0x70c
#define MIPU_RGGB_GAIN_GB_SHIFT 16
#define MIPU_RGGB_GAIN_GB_BITS  16
/* RGGB_GAIN_B: sensel gain, blue; as RGGB_GAIN_R */
#define MIPU_RGGB_GAIN_B_REG   0x70c
#define MIPU_RGGB_GAIN_B_SHIFT 0
#define MIPU_RGGB_GAIN_B_BITS  16
/* RGGB_IN_OFFSET_R: sensel offset before gain, red; added before applying the gain */
#define MIPU_RGGB_IN_OFFSET_R_REG   0x710
#define MIPU_RGGB_IN_OFFSET_R_SHIFT 16
#define MIPU_RGGB_IN_OFFSET_R_BITS  13
/* RGGB_IN_OFFSET_GR: sensel offset before gain, green on red rows; as RGGB_IN_OFFSET_R */
#define MIPU_RGGB_IN_OFFSET_GR_REG   0x710
#define MIPU_RGGB_IN_OFFSET_GR_SHIFT 0
#define MIPU_RGGB_IN_OFFSET_GR_BITS  13
/* RGGB_IN_OFFSET_GB: sensel offset before gain, green on blue rows; as RGGB_IN_OFFSET_R */
#define MIPU_RGGB_IN_OFFSET_GB_REG   0x714
#define MIPU_RGGB_IN_OFFSET_GB_SHIFT 16
#define MIPU_RGGB_IN_OFFSET_GB_BITS  13
/* RGGB_IN_OFFSET_B: sensel offset before gain, blue; as RGGB_IN_OFFSET_R */
#define MIPU_RGGB_IN_OFFSET_B_REG   0x714
#define MIPU_RGGB_IN_OFFSET_B_SHIFT 0
#define MIPU_RGGB_IN_OFFSET_B_BITS  13
/* RGGB_OUT_OFFSET_R: sensel offset after gain, red; added after applying the gain */
#define MIPU_RGGB_OUT_OFFSET_R_REG   0x718
#define MIPU_RGGB_OUT_OFFSET_R_SHIFT 16
#define MIPU_RGGB_OUT_OFFSET_R_BITS  16
/* RGGB_OUT_OFFSET_GR: sensel offset after gain, green on red rows; as RGGB_OUT_OFFSET_R */
#define MIPU_RGGB_OUT_OFFSET_GR_REG   0x718
#define MIPU_RGGB_OUT_OFFSET_GR_SHIFT 0
#define MIPU_RGGB_OUT_OFFSET_GR_BITS  16
/* RGGB_OUT_OFFSET_GB: sensel offset after gain, green on blue rows; as RGGB_OUT_OFFSET_R */
#define MIPU_RGGB_OUT_OFFSET_GB_REG   0x71c
#define MIPU_RGGB_OUT_OFFSET_GB_SHIFT 16
#define MIPU_RGGB_OUT_OFFSET_GB_BITS  16
/* RGGB_OUT_OFFSET_B: sensel offset after gain, blue; as RGGB_OUT_OFFSET_R */
#define MIPU_RGGB_OUT_OFFSET_B_REG   0x71c
#define MIPU_RGGB_OUT_OFFSET_B_SHIFT 0
#define MIPU_RGGB_OUT_OFFSET_B_BITS  16
/* TONE_OFFSET: tone curve input offset; subtracted before applying the curves, one value for all three channels */
#define MIPU_TONE_OFFSET_REG   0x724
#define MIPU_TONE_OFFSET_SHIFT 0
#define MIPU_TONE_OFFSET_BITS  16
/* CMAT_0: RGB primary transform coefficient 0; row R, column R, 1/1024 units (Q10) */
#define MIPU_CMAT_0_REG   0xb00
#define MIPU_CMAT_0_SHIFT 0
#define MIPU_CMAT_0_BITS  13
/* CMAT_1: RGB primary transform coefficient 1; row R, column G */
#define MIPU_CMAT_1_REG   0xb04
#define MIPU_CMAT_1_SHIFT 16
#define MIPU_CMAT_1_BITS  13
/* CMAT_2: RGB primary transform coefficient 2; row R, column B */
#define MIPU_CMAT_2_REG   0xb04
#define MIPU_CMAT_2_SHIFT 0
#define MIPU_CMAT_2_BITS  13
/* CMAT_3: RGB primary transform coefficient 3; row G, column R */
#define MIPU_CMAT_3_REG   0xb08
#define MIPU_CMAT_3_SHIFT 16
#define MIPU_CMAT_3_BITS  13
/* CMAT_4: RGB primary transform coefficient 4; row G, column G */
#define MIPU_CMAT_4_REG   0xb08
#define MIPU_CMAT_4_SHIFT 0
#define MIPU_CMAT_4_BITS  13
/* CMAT_5: RGB primary transform coefficient 5; row G, column B */
#define MIPU_CMAT_5_REG   0xb0c
#define MIPU_CMAT_5_SHIFT 16
#define MIPU_CMAT_5_BITS  13
/* CMAT_6: RGB primary transform coefficient 6; row B, column R */
#define MIPU_CMAT_6_REG   0xb0c
#define MIPU_CMAT_6_SHIFT 0
#define MIPU_CMAT_6_BITS  13
/* CMAT_7: RGB primary transform coefficient 7; row B, column G */
#define MIPU_CMAT_7_REG   0xb10
#define MIPU_CMAT_7_SHIFT 16
#define MIPU_CMAT_7_BITS  13
/* CMAT_8: RGB primary transform coefficient 8; row B, column B */
#define MIPU_CMAT_8_REG   0xb10
#define MIPU_CMAT_8_SHIFT 0
#define MIPU_CMAT_8_BITS  13
/* RGB2YCC_MAT_0: RGB to YCC matrix coefficient 0; row Y, column R, 1/512 units (Q9) */
#define MIPU_RGB2YCC_MAT_0_REG   0xb64
#define MIPU_RGB2YCC_MAT_0_SHIFT 0
#define MIPU_RGB2YCC_MAT_0_BITS  12
/* RGB2YCC_MAT_1: RGB to YCC matrix coefficient 1; row Y, column G, Q9 */
#define MIPU_RGB2YCC_MAT_1_REG   0xb68
#define MIPU_RGB2YCC_MAT_1_SHIFT 16
#define MIPU_RGB2YCC_MAT_1_BITS  12
/* RGB2YCC_MAT_2: RGB to YCC matrix coefficient 2; row Y, column B, Q9 */
#define MIPU_RGB2YCC_MAT_2_REG   0xb68
#define MIPU_RGB2YCC_MAT_2_SHIFT 0
#define MIPU_RGB2YCC_MAT_2_BITS  12
/* RGB2YCC_MAT_3: RGB to YCC matrix coefficient 3; row Cb, column R, Q9 */
#define MIPU_RGB2YCC_MAT_3_REG   0xb6c
#define MIPU_RGB2YCC_MAT_3_SHIFT 16
#define MIPU_RGB2YCC_MAT_3_BITS  12
/* RGB2YCC_MAT_4: RGB to YCC matrix coefficient 4; row Cb, column G, Q9 */
#define MIPU_RGB2YCC_MAT_4_REG   0xb6c
#define MIPU_RGB2YCC_MAT_4_SHIFT 0
#define MIPU_RGB2YCC_MAT_4_BITS  12
/* RGB2YCC_MAT_5: RGB to YCC matrix coefficient 5; row Cb, column B, Q9 */
#define MIPU_RGB2YCC_MAT_5_REG   0xb70
#define MIPU_RGB2YCC_MAT_5_SHIFT 16
#define MIPU_RGB2YCC_MAT_5_BITS  12
/* RGB2YCC_MAT_6: RGB to YCC matrix coefficient 6; row Cr, column R, Q9 */
#define MIPU_RGB2YCC_MAT_6_REG   0xb70
#define MIPU_RGB2YCC_MAT_6_SHIFT 0
#define MIPU_RGB2YCC_MAT_6_BITS  12
/* RGB2YCC_MAT_7: RGB to YCC matrix coefficient 7; row Cr, column G, Q9 */
#define MIPU_RGB2YCC_MAT_7_REG   0xb74
#define MIPU_RGB2YCC_MAT_7_SHIFT 16
#define MIPU_RGB2YCC_MAT_7_BITS  12
/* RGB2YCC_MAT_8: RGB to YCC matrix coefficient 8; row Cr, column B, Q9 */
#define MIPU_RGB2YCC_MAT_8_REG   0xb74
#define MIPU_RGB2YCC_MAT_8_SHIFT 0
#define MIPU_RGB2YCC_MAT_8_BITS  12
/* Y2X_GAIN_TABLE_WEIGHT_B: luma/chroma gain blend weight, table B;
 * the weight of Y2Y_GAIN_TABLE_B and Y2C_GAIN_TABLE_B, 1/256 units (Q8) */
#define MIPU_Y2X_GAIN_TABLE_WEIGHT_B_REG   0xbac
#define MIPU_Y2X_GAIN_TABLE_WEIGHT_B_SHIFT 16
#define MIPU_Y2X_GAIN_TABLE_WEIGHT_B_BITS  16
/* Y2X_GAIN_TABLE_WEIGHT_A: luma/chroma gain blend weight, table A;
 * the weight of Y2Y_GAIN_TABLE_A and Y2C_GAIN_TABLE_A, 1/256 units (Q8) */
#define MIPU_Y2X_GAIN_TABLE_WEIGHT_A_REG   0xbac
#define MIPU_Y2X_GAIN_TABLE_WEIGHT_A_SHIFT 0
#define MIPU_Y2X_GAIN_TABLE_WEIGHT_A_BITS  16
/* LV_DECOMPAND: Live View Decompanding table; 12-bit input to 14-bit linear */
#define MIPU_LV_DECOMPAND_REG 0x2100
#define MIPU_LV_DECOMPAND_N   256
/* TONE_LUT_R: tone curve, red; tone curve on the 15-bit linear input, 205 knots */
#define MIPU_TONE_LUT_R_REG 0x3900
#define MIPU_TONE_LUT_R_N   205
/* TONE_LUT_G: tone curve, green; as TONE_LUT_R */
#define MIPU_TONE_LUT_G_REG 0x3c40
#define MIPU_TONE_LUT_G_N   205
/* TONE_LUT_B: tone curve, blue; as TONE_LUT_R */
#define MIPU_TONE_LUT_B_REG 0x3f80
#define MIPU_TONE_LUT_B_N   205
/* Y2Y_GAIN_TABLE_A: luma gain table A; luma gain against luma, 1/4096 units (Q12) */
#define MIPU_Y2Y_GAIN_TABLE_A_REG 0x5134
#define MIPU_Y2Y_GAIN_TABLE_A_N   257
/* Y2Y_GAIN_TABLE_B: luma gain table B; as Y2Y_GAIN_TABLE_A */
#define MIPU_Y2Y_GAIN_TABLE_B_REG 0x533c
#define MIPU_Y2Y_GAIN_TABLE_B_N   257
/* Y2C_GAIN_TABLE_A: chroma gain table A; chroma gain against luma, 1/4096 units (Q12) */
#define MIPU_Y2C_GAIN_TABLE_A_REG 0x5544
#define MIPU_Y2C_GAIN_TABLE_A_N   257
/* Y2C_GAIN_TABLE_B: chroma gain table B; as Y2C_GAIN_TABLE_A */
#define MIPU_Y2C_GAIN_TABLE_B_REG 0x574c
#define MIPU_Y2C_GAIN_TABLE_B_N   257

#endif /* MIPU_REGS_H */
