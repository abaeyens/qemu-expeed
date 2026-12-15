/*
 * Write the master Expeed's 64 MB NOR flash to the memory card as FLASHMAS.BIN
 *
 * - Supports both XQD and SD cards, if both present uses the SD one.
 * - Shows progress on the rear LCD.
 * - Modifies MMU entry 1 (unused by the Nikon firmware)
 *   to read the flash starting from PA 0.
 * - 1 MB block at a time, i.e. set MMU, read to RAM buffer, restore MMU,
 *   write to memory card, sleep briefly, then do next 1 MB.
 *   (Using a RAM buffer because Nikon's file writing function
 *   writes garbage when given a source address in flash,
 *   likely because IDMAC can't reach the NOR.)
 *
 * Copyright (c) 2026 Arne Baeyens
 *
 * This work is licensed under the terms of the GNU GPL, version 2 or later.
 * See the COPYING file in the top-level directory.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "../armv7/armv7.h"
#include "../z6ii/z6ii.h"
#include "../z6ii/z6ii_text.h"

/* MMU L1 entry VA (1 MB because 1 MB/entry and is second entry) */
#define WINDOW 0x00100000u
/* MMU L1 entry section attributes (read-only + cached + execute never) */
#define SECTION_RO (0x8000u | 0x4000u | 0x0400u | 0x0020u | 0x0010u | 0x0004u | 0x0002u)
/* copy block size, must be 1 MB to match MMU L1 entry size */
#define SLICE 0x00100000u
/* number of blocks to read */
#define SLICES 64u
/* RAM address to use as buffer */
#define BUF 0x90400000u
/* result block address, can be read over PTP/USB */
#define RESULT       0x903f0000u
#define RESULT_WORDS 12u
/* run-once marker, because USB loader calls the entry several times */
#define MARKER (RESULT + 0x40u)
#define MAGIC  0x504d4446u
#define SCALE  8u

enum { ERR_NONE, ERR_NO_CARD, ERR_OPEN, ERR_WRITE, ERR_CLOSE, ERR_MMU };

static void copy_slice(uint32_t dst, uint32_t src)
{
    const volatile uint32_t *s = (const volatile uint32_t *)(uintptr_t)src;
    volatile uint32_t *d = (volatile uint32_t *)(uintptr_t)dst;
    for (uint32_t i = 0; i < SLICE / 4; i++) {
        d[i] = s[i];
    }
}

static Z6iiPlane on_screen(void)
{
    const Z6iiPlaneSaved now = z6ii_plane_save();
    return z6ii_plane_geometry(now.cbase, now.abase);
}

static void bar_box(const Z6iiPlane *p, uint32_t *x, uint32_t *y, uint32_t *w, uint32_t *h)
{
    *x = (p->w / 8) & ~1u;
    *w = (p->w - 2 * *x) & ~1u;
    *h = p->h / 8;
    *y = (p->h - *h) / 2;
}

static void draw_progress(uint32_t slice, uint32_t phase, uint32_t ycc, uint32_t *last_cbase)
{
    const Z6iiPlane p = on_screen();
    if (p.w == 0) {
        return;
    }
    const uint32_t black = z6ii_ycc(0, 0, 0), white = z6ii_ycc(255, 255, 255);
    if (p.cbase != *last_cbase) {
        z6ii_fill(&p, 0, 0, p.w, p.h, black);
        if (slice < SLICES) {
            z6ii_draw_w4(&p, 48, 40, Z6II_W4('M', 'B', 0, 0), SCALE, white);
        }
        *last_cbase = p.cbase;
    }
    if (slice < SLICES) {
        const uint32_t nx = 48 + 3 * 6 * SCALE;
        const uint32_t px = nx + 3 * 6 * SCALE;
        z6ii_fill(&p, nx, 40, 5 * 6 * SCALE, 7 * SCALE, black);
        z6ii_draw_dec(&p, nx, 40, slice, SCALE, white);
        z6ii_draw_w4(&p, px, 40, phase, SCALE, white);
    }
    uint32_t x, y, w, h;
    bar_box(&p, &x, &y, &w, &h);
    const uint32_t filled = (w * slice / SLICES) & ~1u;
    if (filled) {
        z6ii_fill(&p, x, y, filled, h, ycc);
    }
}

static void draw_error(uint32_t word1, uint32_t word2, int with_value, uint32_t value, int with_slice,
                       uint32_t slice)
{
    const Z6iiPlane p = on_screen();
    if (p.w == 0) {
        return;
    }
    const uint32_t white = z6ii_ycc(255, 255, 255);
    z6ii_fill(&p, 0, 0, p.w, p.h, z6ii_ycc(220, 0, 0));
    uint32_t x = z6ii_draw_w4(&p, 48, 40, word1, SCALE, white);
    if (word2) {
        z6ii_draw_w4(&p, x, 40, word2, SCALE, white);
    }
    if (with_value) {
        z6ii_draw_hex(&p, 48, 40 + 9 * SCALE, value, SCALE, white);
    }
    if (with_slice) {
        x = z6ii_draw_w4(&p, 48, 40 + 18 * SCALE, Z6II_W4('M', 'B', 0, 0), SCALE, white);
        z6ii_draw_dec(&p, x + 6 * SCALE, 40 + 18 * SCALE, slice, SCALE, white);
    }
}

Z6II_TASK_PROGRAM_ONCE(task_body, 100, 0x2000, MARKER, MAGIC)
{
    (void)stacd;
    (void)exinf;
    volatile uint32_t *r = (volatile uint32_t *)(uintptr_t)RESULT;
    for (uint32_t i = 0; i < RESULT_WORDS; i++) {
        r[i] = 0;
    }
    r[0] = MAGIC;

    tk_dly_tsk(1000);
    const uint32_t t0 = z6ii_counter_lo();
    uint32_t last_cbase = 0;

    volatile char path[20];
    path[0] = 'B';
    path[1] = ':';
    path[2] = '\\';
    path[3] = 'F';
    path[4] = 'L';
    path[5] = 'A';
    path[6] = 'S';
    path[7] = 'H';
    path[8] = 'M';
    path[9] = 'A';
    path[10] = 'S';
    path[11] = '.';
    path[12] = 'B';
    path[13] = 'I';
    path[14] = 'N';
    path[15] = 0;

    /* See whether SD (B:) or XQD (A:) card is present */
    uint32_t err = ERR_NONE, status = 0, slice = 0;
    if (z6ii_card_is_present(1)) {
        path[0] = 'B';
    } else if (z6ii_card_is_present(0)) {
        path[0] = 'A';
    } else {
        err = ERR_NO_CARD;
    }
    r[1] = err == ERR_NONE ? (uint32_t)path[0] : 0;

    int32_t h = -1;
    int mmu_in_slice = 0;

    volatile uint32_t *e = armv7_l1_entry(WINDOW);
    const uint32_t entry = *e;
    r[10] = entry;
    if (err == ERR_NONE && (entry & 3u) != 0) {
        err = ERR_MMU;
        status = entry;
    }
    /* Delete any existing FLASHMAS.BIN and create an empty new one */
    if (err == ERR_NONE) {
        z6ii_file_delete((const char *)path);
        h = z6ii_file_create((const char *)path);
        r[2] = (uint32_t)h;
        if (h < 0) {
            err = ERR_OPEN;
            status = (uint32_t)h;
        }
        z6ii_once_alive(MARKER);
    }
    /* Write out the NOR flash per 1 MB block */
    if (err == ERR_NONE) {
        for (; slice < SLICES; slice++) {
            /* draw progress often so in case the camera freezes, we know where we got stuck */
            draw_progress(slice, Z6II_W4('R', 'D', 0, 0), z6ii_ycc(255, 255, 255), &last_cbase);
            const uint32_t mapped = slice * SLICE | SECTION_RO;
            armv7_l1_set(WINDOW, mapped);
            z6ii_dcache_invalidate(WINDOW, SLICE);
            copy_slice(BUF, WINDOW);
            z6ii_dcache_invalidate(WINDOW, SLICE);
            const uint32_t seen = *e;
            armv7_l1_set(WINDOW, entry);
            if (seen != mapped) {
                err = ERR_MMU;
                status = seen;
                mmu_in_slice = 1;
                break;
            }
            z6ii_dcache_clean(BUF, SLICE);
            draw_progress(slice, Z6II_W4('W', 'R', 0, 0), z6ii_ycc(255, 255, 255), &last_cbase);
            uint32_t put = 0;
            const int32_t st = z6ii_file_write(h, (const void *)(uintptr_t)BUF, SLICE, &put);
            r[4] = (uint32_t)st;
            r[5] = put;
            if (st != 0 || put != SLICE) {
                err = ERR_WRITE;
                status = st != 0 ? (uint32_t)st : put;
                break;
            }
            r[3] = slice + 1;
            z6ii_once_alive(MARKER);
            tk_dly_tsk(10);
        }
        const int32_t cst = z6ii_file_close(h);
        r[7] = (uint32_t)cst;
        if (err == ERR_NONE && cst != 0) {
            err = ERR_CLOSE;
            status = (uint32_t)cst;
        }
    }
    r[6] = err;
    r[11] = status;
    r[9] = (z6ii_counter_lo() - t0) / (Z6II_COUNTER_HZ / 1000u);
    __asm__ volatile("dmb" : : : "memory");
    r[8] = 1;

    switch (err) {
    case ERR_NONE:
        last_cbase = 0;
        draw_progress(SLICES, 0, z6ii_ycc(0, 200, 0), &last_cbase);
        tk_dly_tsk(1000);
        break;
    case ERR_NO_CARD:
        draw_error(Z6II_W4('N', 'O', ' ', 0), Z6II_W4('C', 'A', 'R', 'D'), 0, 0, 0, 0);
        break;
    case ERR_OPEN:
        draw_error(Z6II_W4('O', 'P', 'E', 'N'), 0, 1, status, 0, 0);
        break;
    case ERR_WRITE:
        draw_error(Z6II_W4('W', 'R', 'I', 'T'), Z6II_W4('E', 0, 0, 0), 1, status, 1, slice);
        break;
    case ERR_MMU:
        draw_error(Z6II_W4('M', 'M', 'U', 0), 0, 1, status, mmu_in_slice, slice);
        break;
    default:
        draw_error(Z6II_W4('C', 'L', 'O', 'S'), Z6II_W4('E', 0, 0, 0), 1, status, 0, 0);
        break;
    }
    z6ii_once_release(MARKER);
    tk_ext_tsk();
}
