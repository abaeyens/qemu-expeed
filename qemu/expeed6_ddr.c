/*
 * The Expeed 6 DDR controller
 *
 * Always responds with that the DRAM training succeeded,
 * doesn't emulate any of the training.
 *
 * Copyright (c) 2026 Arne Baeyens
 *
 * This work is licensed under the terms of the GNU GPL, version 2 or later.
 * See the COPYING file in the top-level directory.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "expeed6.h"

#define DDR_CTRL0_BASE   0x20030000
#define DDR_CTRL1_BASE   0x20050000
#define DDR_TRAIN_ERR    0x16c
#define TYPE_EXPEED6_DDR "expeed6-ddr"
OBJECT_DECLARE_SIMPLE_TYPE(Expeed6DdrState, EXPEED6_DDR)

struct Expeed6DdrState {
    SysBusDevice parent_obj;
    MemoryRegion mmio[2];
};

static uint64_t ddr_read(void *opaque, hwaddr off, unsigned size)
{
    if (off == DDR_TRAIN_ERR) {
        /* training always successful */
        return 0;
    }
    return allones_read(opaque, off, size);
}

static void ddr_write(void *opaque, hwaddr off, uint64_t val, unsigned size)
{
    allones_write(opaque, off, val, size);
}

static const MemoryRegionOps ddr_ops = {
    .read = ddr_read,
    .write = ddr_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 1, .max_access_size = 8 },
};

static void ddr_realize(DeviceState *dev, Error **errp)
{
    Expeed6DdrState *s = EXPEED6_DDR(dev);

    memory_region_init_io(&s->mmio[0], OBJECT(dev), &ddr_ops, (void *)(uintptr_t)DDR_CTRL0_BASE, "expeed6.ddr0",
                          0x1000);
    memory_region_init_io(&s->mmio[1], OBJECT(dev), &ddr_ops, (void *)(uintptr_t)DDR_CTRL1_BASE, "expeed6.ddr1",
                          0x1000);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->mmio[0]);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->mmio[1]);
}

static void ddr_class_init(ObjectClass *oc, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(oc);

    dc->realize = ddr_realize;
}

static const TypeInfo ddr_info = {
    .name = TYPE_EXPEED6_DDR,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(Expeed6DdrState),
    .class_init = ddr_class_init,
};

static void ddr_register_types(void)
{
    type_register_static(&ddr_info);
}

type_init(ddr_register_types)

void expeed6_install_ddr(MemoryRegion *root)
{
    DeviceState *dev = qdev_new(TYPE_EXPEED6_DDR);
    sysbus_realize_and_unref(SYS_BUS_DEVICE(dev), &error_fatal);
    expeed6_map_mmio(root, SYS_BUS_DEVICE(dev), 0, DDR_CTRL0_BASE);
    expeed6_map_mmio(root, SYS_BUS_DEVICE(dev), 1, DDR_CTRL1_BASE);
}
