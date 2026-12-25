/*
 * The Expeed 6 system counter at 0x04266000
 *
 * A programmable (start/stop/set) 64-bit up-counter at 48 MHz,
 * and also the timing source for the generic timer.
 *
 * Copyright (c) 2026 Arne Baeyens
 *
 * This work is licensed under the terms of the GNU GPL, version 2 or later.
 * See the COPYING file in the top-level directory.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "expeed6.h"
#include "migration/vmstate.h"

#define FREERUN_BASE         0x04266000
#define FREERUN_HZ           48000000
#define FREERUN_CR_EN        0x1
#define FREERUN_CR_MASK      0x3
#define FREERUN_RESET_CR     0
#define TYPE_EXPEED6_COUNTER "expeed6-counter"
OBJECT_DECLARE_SIMPLE_TYPE(Expeed6CounterState, EXPEED6_COUNTER)

struct Expeed6CounterState {
    SysBusDevice parent_obj;
    MemoryRegion mmio;
    ARMCPU *cpu[NUM_CPU];
    uint32_t cr;
    uint64_t base_count;
    int64_t base_ns;
};

static uint64_t counter_count(void *opaque)
{
    Expeed6CounterState *s = opaque;

    if (!(s->cr & FREERUN_CR_EN)) {
        return s->base_count;
    }
    return s->base_count +
           muldiv64(qemu_clock_get_ns(QEMU_CLOCK_VIRTUAL) - s->base_ns, FREERUN_HZ, NANOSECONDS_PER_SECOND);
}

static int64_t counter_deadline_ns(void *opaque, uint64_t count)
{
    Expeed6CounterState *s = opaque;
    uint64_t now = counter_count(s);

    if (!(s->cr & FREERUN_CR_EN)) {
        return INT64_MAX;
    }
    if (count <= now) {
        return qemu_clock_get_ns(QEMU_CLOCK_VIRTUAL);
    }
    if (count - s->base_count >= muldiv64(INT64_MAX - s->base_ns, FREERUN_HZ, NANOSECONDS_PER_SECOND)) {
        return INT64_MAX;
    }
    return s->base_ns + muldiv64(count - s->base_count, NANOSECONDS_PER_SECOND, FREERUN_HZ) + 1;
}

static const ARMSystemCounterOps counter_gt_ops = {
    .count = counter_count,
    .deadline_ns = counter_deadline_ns,
};

static void counter_set(Expeed6CounterState *s, uint32_t cr, uint64_t count)
{
    s->cr = cr & FREERUN_CR_MASK;
    s->base_count = count;
    s->base_ns = qemu_clock_get_ns(QEMU_CLOCK_VIRTUAL);
    for (int c = 0; c < NUM_CPU; c++) {
        if (s->cpu[c]) {
            arm_gt_counter_changed(s->cpu[c]);
        }
    }
}

static uint64_t freerun_read(void *opaque, hwaddr off, unsigned size)
{
    Expeed6CounterState *s = opaque;
    uint64_t ones = (size >= 8) ? ~0ULL : ((1ULL << (size * 8)) - 1);

    if (off == 0x00) {
        return (ones & ~(uint64_t)FREERUN_CR_MASK) | s->cr;
    }
    if (off == 0x08 || off == 0x0c) {
        uint64_t ticks = counter_count(s);
        if (off == 0x08 && size == 8) {
            return ticks;
        }
        return (off == 0x08 ? ticks : ticks >> 32) & 0xffffffffULL;
    }
    return ones;
}

static void freerun_write(void *opaque, hwaddr off, uint64_t val, unsigned size)
{
    Expeed6CounterState *s = opaque;
    uint64_t count = counter_count(s);

    if (off == 0x00) {
        counter_set(s, val, count);
    } else if (off == 0x08 && size == 8) {
        counter_set(s, s->cr, val);
    } else if (off == 0x08 && size == 4) {
        counter_set(s, s->cr, deposit64(count, 0, 32, val));
    } else if (off == 0x0c && size == 4) {
        counter_set(s, s->cr, deposit64(count, 32, 32, val));
    } else {
        allones_write((void *)(uintptr_t)FREERUN_BASE, off, val, size);
    }
}

static const MemoryRegionOps freerun_ops = {
    .read = freerun_read,
    .write = freerun_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 1, .max_access_size = 8 },
};

static void counter_realize(DeviceState *dev, Error **errp)
{
    Expeed6CounterState *s = EXPEED6_COUNTER(dev);

    memory_region_init_io(&s->mmio, OBJECT(dev), &freerun_ops, s, "expeed6.freerun", 0x1000);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->mmio);
}

static void counter_reset_enter(Object *obj, ResetType type)
{
    Expeed6CounterState *s = EXPEED6_COUNTER(obj);

    s->cr = FREERUN_RESET_CR;
    s->base_count = 0;
    s->base_ns = qemu_clock_get_ns(QEMU_CLOCK_VIRTUAL);
}

static const VMStateDescription vmstate_counter = {
    .name = TYPE_EXPEED6_COUNTER,
    .version_id = 1,
    .minimum_version_id = 1,
    .fields = (const VMStateField[]){ VMSTATE_UINT32(cr, Expeed6CounterState),
                                      VMSTATE_UINT64(base_count, Expeed6CounterState),
                                      VMSTATE_INT64(base_ns, Expeed6CounterState), VMSTATE_END_OF_LIST() }
};

static void counter_class_init(ObjectClass *oc, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(oc);
    ResettableClass *rc = RESETTABLE_CLASS(oc);

    dc->realize = counter_realize;
    dc->vmsd = &vmstate_counter;
    rc->phases.enter = counter_reset_enter;
}

static const TypeInfo counter_info = {
    .name = TYPE_EXPEED6_COUNTER,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(Expeed6CounterState),
    .class_init = counter_class_init,
};

static void counter_register_types(void)
{
    type_register_static(&counter_info);
}

type_init(counter_register_types)

void expeed6_install_counter(MemoryRegion *root, Expeed6State *st)
{
    DeviceState *dev = qdev_new(TYPE_EXPEED6_COUNTER);
    Expeed6CounterState *s = EXPEED6_COUNTER(dev);

    sysbus_realize_and_unref(SYS_BUS_DEVICE(dev), &error_fatal);
    for (int c = 0; c < NUM_CPU; c++) {
        s->cpu[c] = st->cpu[c];
        arm_gt_set_counter(st->cpu[c], &counter_gt_ops, s);
    }
    expeed6_map_mmio(root, SYS_BUS_DEVICE(dev), 0, FREERUN_BASE);
}
