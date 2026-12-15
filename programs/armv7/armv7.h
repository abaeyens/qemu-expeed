/*
 * ARMv7-A helpers for our own bare-metal code, independent of the camera's firmware
 *
 * header-only so a program stays one position-independent blob
 *
 * Copyright (c) 2026 Arne Baeyens
 *
 * This work is licensed under the terms of the GNU GPL, version 2 or later.
 * See the COPYING file in the top-level directory.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef ARMV7_H
#define ARMV7_H

#include <stdint.h>

/* Read through TTBR0 the MMU L1 entry that maps `va` */
static inline volatile uint32_t *armv7_l1_entry(uint32_t va)
{
    uint32_t ttbr0;
    __asm__ volatile("mrc p15, 0, %0, c2, c0, 0" : "=r"(ttbr0));
    return (volatile uint32_t *)(uintptr_t)((ttbr0 & 0xffffc000u) + (va >> 20) * 4);
}

/**
 * Replace the MMU L1 entry at 'va' with the new 'entry'
 *
 * Written according to ARM DDI 0406C.b B3.10.1 (p. B3-1384).
 * The clean goes to DCCMVAC because the firmware's table walks aren't cached.
 * @va: the virtual address, pointing to the entry to modify in the MMU L1
 * @entry: the new L1 entry value
 */
static inline void armv7_l1_set(uint32_t va, uint32_t entry)
{
    volatile uint32_t *e = armv7_l1_entry(va);
    *e = entry;
    __asm__ volatile("mcr p15, 0, %0, c7, c10, 1\n\t"
                     "dsb\n\t"
                     "mcr p15, 0, %1, c8, c3, 3\n\t"
                     "mcr p15, 0, %2, c7, c1, 6\n\t"
                     "dsb\n\t"
                     "isb"
                     :
                     : "r"(e), "r"(va & 0xfff00000u), "r"(0)
                     : "memory");
}

#endif
