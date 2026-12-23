/*
 * The Expeed 6 DRAM window decoder
 *
 * Memory window decoder that maps PAs to DRAM following register 0x20016000.
 * Note: If not set, on the Z 6II master Expeed (two channels of 1 GiB)
 *       DRAM shows up with bases 0x40000000 and 0xa0000000.
 *
 * Copyright (c) 2026 Arne Baeyens
 *
 * This work is licensed under the terms of the GNU GPL, version 2 or later.
 * See the COPYING file in the top-level directory.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "expeed6.h"
#include "hw/qdev-properties.h"
#include "qapi/qapi-events-run-state.h"
#include "sysemu/cpus.h"

#define DRAMWIN_BASE         0x20016000
#define DRAMWIN_SIZE         0x1000
#define DRAMWIN_EN0          0x000
#define DRAMWIN_TABLE0       0x020
#define DRAMWIN_EN1          0xd40
#define DRAMWIN_TABLE1       0xd50
#define DRAMWIN_NWIN         2
#define DRAMWIN_GB           0x40000000ULL
#define DRAMWIN_POR_LO       0x40000000ULL
#define DRAMWIN_POR_HI       0xa0000000ULL
#define DRAMWIN_LLI_END      0x50000000ULL
#define DRAMWIN_SPAN_END     0x100000000ULL
#define DRAMWIN_LOG_MAX      16
#define TYPE_EXPEED6_DRAMWIN "expeed6-dramwin"
OBJECT_DECLARE_SIMPLE_TYPE(Expeed6DramwinState, EXPEED6_DRAMWIN)

struct Expeed6DramwinState {
    SysBusDevice parent_obj;
    MemoryRegion mmio;
    MemoryRegion por[2];
    MemoryRegion win[DRAMWIN_NWIN];
    MemoryRegion nomem_lo, nomem_hi;
    MemoryRegion *ram;
    bool master;
    uint32_t reg[DRAMWIN_SIZE / 4];
    bool por_off;

    bool hung;
    unsigned logged;
};

static const char *dramwin_tag(Expeed6DramwinState *s)
{
    return s->master ? "" : ".sla";
}

static bool dramwin_window(Expeed6DramwinState *s, int i, uint64_t *base, uint64_t *size, uint64_t *doff)
{
    *doff = 0;
    for (int j = 0; j < i; j++) {
        *doff += s->reg[DRAMWIN_TABLE0 / 4 + 2 * j];
    }
    *size = s->reg[DRAMWIN_TABLE0 / 4 + 2 * i];
    *base = s->reg[DRAMWIN_TABLE0 / 4 + 2 * i + 1];
    if (*base + *size > DRAMWIN_SPAN_END) {
        *size = DRAMWIN_SPAN_END - *base;
    }
    return s->por_off && (s->reg[DRAMWIN_EN0 / 4] & 1) && *size;
}

static void dramwin_log(Expeed6DramwinState *s, const char *fmt, ...) G_GNUC_PRINTF(2, 3);

static void dramwin_log(Expeed6DramwinState *s, const char *fmt, ...)
{
    va_list ap;

    if (s->logged >= DRAMWIN_LOG_MAX) {
        return;
    }
    s->logged++;
    fprintf(stderr, "expeed6.dramwin%s: ", dramwin_tag(s));
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "%s\n", s->logged == DRAMWIN_LOG_MAX ? " (further ones not printed)" : "");
}

static void dramwin_update(Expeed6DramwinState *s)
{
    const uint64_t ram_end = memory_region_size(s->ram);

    memory_region_transaction_begin();
    for (int i = 0; i < 2; i++) {
        memory_region_set_enabled(&s->por[i], !s->por_off);
    }
    memory_region_set_enabled(&s->nomem_lo, !s->por_off);
    for (int i = 0; i < DRAMWIN_NWIN; i++) {
        uint64_t base, size, doff;
        const bool on = dramwin_window(s, i, &base, &size, &doff);

        const uint64_t lo = doff, hi = MIN(doff + size, ram_end);

        if (on && hi > lo) {
            memory_region_set_alias_offset(&s->win[i], lo);
            memory_region_set_size(&s->win[i], hi - lo);
            memory_region_set_address(&s->win[i], base + (lo - doff));
        }
        memory_region_set_enabled(&s->win[i], on && hi > lo);
        if (on && doff + size > ram_end) {
            dramwin_log(s,
                        "window %d (0x%" PRIx64 " bytes at 0x%08" PRIx64 ") runs 0x%" PRIx64 " bytes past the "
                        "machine's DRAM, which read 0",
                        i, size, base, doff + size - ram_end);
        }
    }
    memory_region_transaction_commit();
}

static uint64_t dramwin_read(void *opaque, hwaddr off, unsigned size)
{
    Expeed6DramwinState *s = opaque;

    return s->reg[off / 4];
}

static void dramwin_write(void *opaque, hwaddr off, uint64_t val, unsigned size)
{
    Expeed6DramwinState *s = opaque;
    const bool group0 = off == DRAMWIN_EN0 || (off >= DRAMWIN_TABLE0 && off < DRAMWIN_TABLE0 + 8 * DRAMWIN_NWIN);
    const bool group1 = off == DRAMWIN_EN1 || (off >= DRAMWIN_TABLE1 && off < DRAMWIN_TABLE1 + 8 * DRAMWIN_NWIN);

    s->reg[off / 4] = val;
    if (off == DRAMWIN_EN0 && val) {
        s->por_off = true;
    }
    if (group0 && s->por_off) {
        dramwin_update(s);
    }
    if ((group0 || group1) && (s->reg[DRAMWIN_EN1 / 4] & 1) &&
        memcmp(&s->reg[DRAMWIN_TABLE0 / 4], &s->reg[DRAMWIN_TABLE1 / 4], 8 * DRAMWIN_NWIN)) {
        dramwin_log(s,
                    "+0x%03" HWADDR_PRIx " <- 0x%08" PRIx64 ", pc=%08x: the enabled second group (+0xd50) differs "
                    "from the first; the model decodes by the first",
                    off, val, guest_pc());
    }
}

static const MemoryRegionOps dramwin_ops = {
    .read = dramwin_read,
    .write = dramwin_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4 },
};

static bool dramwin_inside(Expeed6DramwinState *s, uint64_t addr)
{
    if (!s->por_off) {
        return (addr >= DRAMWIN_POR_LO && addr < DRAMWIN_POR_LO + DRAMWIN_GB) ||
               (addr >= DRAMWIN_POR_HI && addr < DRAMWIN_POR_HI + DRAMWIN_GB);
    }
    for (int i = 0; i < DRAMWIN_NWIN; i++) {
        uint64_t base, size, doff;

        if (dramwin_window(s, i, &base, &size, &doff) && addr >= base && addr - base < size) {
            return true;
        }
    }
    return false;
}

static MemTxResult dramwin_nomem(Expeed6DramwinState *s, uint64_t addr, bool write, uint64_t val, unsigned size,
                                 MemTxAttrs attrs)
{
    const bool vcpu = current_cpu && qemu_in_vcpu_thread();
    const char *what = write ? "write" : "read";
    g_autofree char *who =
        vcpu ? g_strdup_printf("cpu %d pc=%08x", current_cpu->cpu_index, guest_pc()) : g_strdup("a device");
    g_autofree char *data = write ? g_strdup_printf(" of 0x%" PRIx64, val) : g_strdup("");

    if (!vcpu && !attrs.unspecified) {
        return MEMTX_OK;
    }
    if (dramwin_inside(s, addr)) {
        dramwin_log(s, "%s%s at 0x%08" PRIx64 " (%u bytes) by %s: DRAM the machine does not back, %s", what, data,
                    addr, size, who, write ? "lost" : "read 0");
    } else if (!s->por_off) {
        dramwin_log(s,
                    "%s%s at 0x%08" PRIx64 " (%u bytes) by %s before the enable: no memory there in the power-on "
                    "decode, %s",
                    what, data, addr, size, who, write ? "lost" : "read 0");
    } else if (!s->hung) {
        s->hung = true;
        fprintf(stderr,
                "expeed6.dramwin%s: %s%s at 0x%08" PRIx64 " (%u bytes) by %s, outside the DRAM windows: the "
                "camera hangs on such an access; machine stopped (guest-panicked; a read returned 0)\n",
                dramwin_tag(s), what, data, addr, size, who);
        qapi_event_send_guest_panicked(GUEST_PANIC_ACTION_PAUSE, NULL);
        if (vcpu) {
            vm_stop(RUN_STATE_GUEST_PANICKED);
        } else {
            qemu_system_vmstop_request_prepare();
            qemu_system_vmstop_request(RUN_STATE_GUEST_PANICKED);
        }
    }
    return MEMTX_OK;
}

static MemTxResult dramwin_nomem_lo_read(void *opaque, hwaddr off, uint64_t *data, unsigned size, MemTxAttrs attrs)
{
    *data = 0;
    return dramwin_nomem(opaque, DRAMWIN_POR_LO + off, false, 0, size, attrs);
}

static MemTxResult dramwin_nomem_lo_write(void *opaque, hwaddr off, uint64_t data, unsigned size, MemTxAttrs attrs)
{
    return dramwin_nomem(opaque, DRAMWIN_POR_LO + off, true, data, size, attrs);
}

static MemTxResult dramwin_nomem_hi_read(void *opaque, hwaddr off, uint64_t *data, unsigned size, MemTxAttrs attrs)
{
    *data = 0;
    return dramwin_nomem(opaque, DRAMWIN_LLI_END + off, false, 0, size, attrs);
}

static MemTxResult dramwin_nomem_hi_write(void *opaque, hwaddr off, uint64_t data, unsigned size, MemTxAttrs attrs)
{
    return dramwin_nomem(opaque, DRAMWIN_LLI_END + off, true, data, size, attrs);
}

static const MemoryRegionOps dramwin_nomem_lo_ops = {
    .read_with_attrs = dramwin_nomem_lo_read,
    .write_with_attrs = dramwin_nomem_lo_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 1, .max_access_size = 8 },
};

static const MemoryRegionOps dramwin_nomem_hi_ops = {
    .read_with_attrs = dramwin_nomem_hi_read,
    .write_with_attrs = dramwin_nomem_hi_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 1, .max_access_size = 8 },
};

static void dramwin_run_state(void *opaque, bool running, RunState state)
{
    Expeed6DramwinState *s = opaque;

    if (running) {
        s->hung = false;
    }
}

static void dramwin_realize(DeviceState *dev, Error **errp)
{
    Expeed6DramwinState *s = EXPEED6_DRAMWIN(dev);
    const uint64_t ram_size = memory_region_size(s->ram);

    if (ram_size != 2 * DRAMWIN_GB) {
        error_setg(errp,
                   "expeed6-dramwin: the RAM (0x%" PRIx64 " bytes) must be DRAM's 2 GB, the power-on decode's two "
                   "halves",
                   ram_size);
        return;
    }
    memory_region_init_io(&s->mmio, OBJECT(dev), &dramwin_ops, s, "expeed6.dramwin", DRAMWIN_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->mmio);
    memory_region_init_alias(&s->por[0], OBJECT(dev), "expeed6.dramwin.por-lo", s->ram, 0, DRAMWIN_GB);
    memory_region_init_alias(&s->por[1], OBJECT(dev), "expeed6.dramwin.por-hi", s->ram, DRAMWIN_GB, DRAMWIN_GB);
    for (int i = 0; i < DRAMWIN_NWIN; i++) {
        g_autofree char *name = g_strdup_printf("expeed6.dramwin.win%d", i);

        memory_region_init_alias(&s->win[i], OBJECT(dev), name, s->ram, 0, ram_size);
        memory_region_set_enabled(&s->win[i], false);
    }
    memory_region_init_io(&s->nomem_lo, OBJECT(dev), &dramwin_nomem_lo_ops, s, "expeed6.dramwin.nomem-lo",
                          DRAMWIN_LLI_END - DRAMWIN_POR_LO);
    memory_region_init_io(&s->nomem_hi, OBJECT(dev), &dramwin_nomem_hi_ops, s, "expeed6.dramwin.nomem-hi",
                          DRAMWIN_SPAN_END - DRAMWIN_LLI_END);
    qemu_add_vm_change_state_handler(dramwin_run_state, s);
}

static void dramwin_reset_enter(Object *obj, ResetType type)
{
    Expeed6DramwinState *s = EXPEED6_DRAMWIN(obj);

    memset(s->reg, 0, sizeof(s->reg));
    s->por_off = false;
}

static void dramwin_reset_hold(Object *obj, ResetType type)
{
    dramwin_update(EXPEED6_DRAMWIN(obj));
}

static int dramwin_post_load(void *opaque, int version_id)
{
    dramwin_update(opaque);
    return 0;
}

static const VMStateDescription vmstate_dramwin = {
    .name = TYPE_EXPEED6_DRAMWIN,
    .version_id = 1,
    .minimum_version_id = 1,
    .post_load = dramwin_post_load,
    .fields = (const VMStateField[]){ VMSTATE_UINT32_ARRAY(reg, Expeed6DramwinState, DRAMWIN_SIZE / 4),
                                      VMSTATE_BOOL(por_off, Expeed6DramwinState), VMSTATE_END_OF_LIST() }
};

static Property dramwin_props[] = {
    DEFINE_PROP_LINK("ram", Expeed6DramwinState, ram, TYPE_MEMORY_REGION, MemoryRegion *),
    DEFINE_PROP_BOOL("master", Expeed6DramwinState, master, true),
    DEFINE_PROP_END_OF_LIST(),
};

static void dramwin_class_init(ObjectClass *oc, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(oc);
    ResettableClass *rc = RESETTABLE_CLASS(oc);

    dc->realize = dramwin_realize;
    dc->vmsd = &vmstate_dramwin;
    device_class_set_props(dc, dramwin_props);
    rc->phases.enter = dramwin_reset_enter;
    rc->phases.hold = dramwin_reset_hold;
}

static const TypeInfo dramwin_info = {
    .name = TYPE_EXPEED6_DRAMWIN,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(Expeed6DramwinState),
    .class_init = dramwin_class_init,
};

static void dramwin_register_types(void)
{
    type_register_static(&dramwin_info);
}

type_init(dramwin_register_types)

void expeed6_install_dramwin(MemoryRegion *root, MemoryRegion *ram, bool master)
{
    DeviceState *dev = qdev_new(TYPE_EXPEED6_DRAMWIN);
    Expeed6DramwinState *s = EXPEED6_DRAMWIN(dev);

    object_property_set_link(OBJECT(dev), "ram", OBJECT(ram), &error_fatal);
    qdev_prop_set_bit(dev, "master", master);
    sysbus_realize_and_unref(SYS_BUS_DEVICE(dev), &error_fatal);
    expeed6_map_mmio(root, SYS_BUS_DEVICE(dev), 0, DRAMWIN_BASE);
    memory_region_add_subregion_overlap(root, DRAMWIN_POR_LO, &s->por[0], 4);
    memory_region_add_subregion_overlap(root, DRAMWIN_POR_HI, &s->por[1], 4);
    memory_region_add_subregion_overlap(root, DRAMWIN_POR_LO, &s->nomem_lo, 3);
    for (int i = 0; i < DRAMWIN_NWIN; i++) {
        memory_region_add_subregion_overlap(root, 0, &s->win[i], 1);
    }
    memory_region_add_subregion_overlap(root, DRAMWIN_LLI_END, &s->nomem_hi, 0);
    dramwin_update(s);
}
