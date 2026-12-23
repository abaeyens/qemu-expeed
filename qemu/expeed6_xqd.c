/*
 * Very rough and simplistic model of an XQD card
 *
 * Sufficient for DSC BootLoader Ver 0.03 to read SAPP.BIN,
 * please don't expect anything more of it.
 *
 * XQD is a trademark of Sony Corporation.
 *
 * Copyright (c) 2026 Arne Baeyens
 *
 * This work is licensed under the terms of the GNU GPL, version 2 or later.
 * See the COPYING file in the top-level directory.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "expeed6.h"
#include "hw/pci/pci.h"
#include "hw/pci/pci_device.h"
#include "hw/qdev-properties.h"
#include "hw/qdev-properties-system.h"
#include "sysemu/block-backend.h"

#define XQD_SECTOR       2048
#define XQD_BAR_SIZE     0x1000
#define XQD_ST_READY     0x80u
#define XQD_ST_DATA      0x20u
#define XQD_ST_ACK       0x80000000u
#define XQD_CTRL_EXEC    0x80u
#define XQD_CTRL_DATA    0x20u
#define XQD_CMD_INFO     0x08u
#define XQD_CMD_INFO2    0x01000002u
#define XQD_CMD_READ     0x28u
#define TYPE_EXPEED6_XQD "expeed6-xqd"
OBJECT_DECLARE_SIMPLE_TYPE(Expeed6XqdState, EXPEED6_XQD)

struct Expeed6XqdState {
    PCIDevice parent_obj;
    MemoryRegion mmio;
    BlockBackend *blk;
    uint32_t cmd[4];
    uint32_t dma_lo, dma_hi, dma_len;
    uint32_t int_en;
    uint32_t resp[4];
    uint32_t ipend;
    bool busy;

    uint64_t pos;
    uint64_t left;
    bool info;
};

static void xqd_update_irq(Expeed6XqdState *s)
{
    pci_set_irq(PCI_DEVICE(s), (s->ipend & s->int_en) != 0);
}

static void xqd_complete(Expeed6XqdState *s, uint32_t st)
{
    memset(s->resp, 0, sizeof(s->resp));
    s->resp[0] = st;
    s->left = 0;
    s->busy = false;
    s->ipend |= XQD_ST_READY;
}

static void xqd_exec(Expeed6XqdState *s)
{
    s->busy = true;
    s->ipend = 0;
    switch (s->cmd[0]) {
    case XQD_CMD_INFO:
    case XQD_CMD_INFO2:
        s->info = true;
        s->pos = 0;
        s->left = XQD_SECTOR;
        s->ipend |= XQD_ST_DATA;
        break;
    case XQD_CMD_READ:
        s->info = false;
        s->pos = (uint64_t)s->cmd[1] * XQD_SECTOR;
        s->left = (uint64_t)s->cmd[3] * XQD_SECTOR;
        if (!s->left || s->pos + s->left > (uint64_t)blk_getlength(s->blk)) {
            warn_report("xqd: read of %u sectors at %u past the medium", s->cmd[3], s->cmd[1]);
            xqd_complete(s, 1);
            break;
        }
        s->ipend |= XQD_ST_DATA;
        break;
    default:
        qemu_log_mask(LOG_UNIMP, "xqd: command %08x %08x %08x %08x not modelled, completed with status 1\n",
                      s->cmd[0], s->cmd[1], s->cmd[2], s->cmd[3]);
        xqd_complete(s, 1);
        break;
    }
    xqd_update_irq(s);
}

static void xqd_data(Expeed6XqdState *s)
{
    s->ipend &= ~XQD_ST_DATA;
    const uint64_t n = MIN((uint64_t)s->dma_len, s->left);
    if (n < s->dma_len) {
        warn_report("xqd: data phase of %u bytes, only %" PRIu64 " left in the command", s->dma_len, n);
    }
    g_autofree uint8_t *buf = g_malloc0(n);
    if (!s->info && blk_pread(s->blk, s->pos, n, buf, 0) < 0) {
        warn_report("xqd: medium read at %" PRIu64 " failed", s->pos);
        xqd_complete(s, 1);
        xqd_update_irq(s);
        return;
    }

    if (s->info && s->pos <= 0x20 && s->pos + n >= 0x22) {
        stw_le_p(buf + 0x20 - s->pos, XQD_SECTOR);
    }
    pci_dma_write(PCI_DEVICE(s), (uint64_t)s->dma_hi << 32 | s->dma_lo, buf, n);
    s->pos += n;
    s->left -= n;
    if (s->left) {
        s->ipend |= XQD_ST_DATA;
    } else {
        xqd_complete(s, 0);
    }
    xqd_update_irq(s);
}

static uint64_t xqd_reg_read(void *opaque, hwaddr off, unsigned size)
{
    Expeed6XqdState *s = opaque;
    uint32_t v = 0;
    if (off < 0x10) {
        v = s->cmd[off / 4];
    } else if (off >= 0x40 && off < 0x50) {
        v = s->resp[(off - 0x40) / 4];
    } else if (off == 0x18) {
        v = s->dma_lo;
    } else if (off == 0x1c) {
        v = s->dma_hi;
    } else if (off == 0x20) {
        v = s->dma_len;
    } else if (off == 0x28) {
        v = s->int_en;
    } else if (off == 0x6c) {
        v = s->ipend | (s->busy ? 0 : XQD_ST_READY);
    }

    return v;
}

static void xqd_reg_write(void *opaque, hwaddr off, uint64_t val, unsigned size)
{
    Expeed6XqdState *s = opaque;

    if (off < 0x10) {
        s->cmd[off / 4] = val;
    } else if (off == 0x18) {
        s->dma_lo = val;
    } else if (off == 0x1c) {
        s->dma_hi = val;
    } else if (off == 0x20) {
        s->dma_len = val;
    } else if (off == 0x28) {
        s->int_en = val;
        xqd_update_irq(s);
    } else if (off == 0x2c) {
        if (val & XQD_CTRL_EXEC) {
            xqd_exec(s);
        } else if ((val & XQD_CTRL_DATA) && s->left) {
            xqd_data(s);
        }
    } else if (off == 0x6c) {
        if (val & XQD_ST_ACK) {
            s->ipend = 0;
            xqd_update_irq(s);
        }
    } else {
        qemu_log_mask(LOG_UNIMP, "xqd: write %08x to +0x%02x not modelled\n", (uint32_t)val, (unsigned)off);
    }
}

static const MemoryRegionOps xqd_ops = {
    .read = xqd_reg_read,
    .write = xqd_reg_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4 },
};

static void xqd_reset(DeviceState *dev)
{
    Expeed6XqdState *s = EXPEED6_XQD(dev);
    memset(s->cmd, 0, sizeof(s->cmd));
    memset(s->resp, 0, sizeof(s->resp));
    s->dma_lo = s->dma_hi = s->dma_len = s->int_en = 0;
    s->ipend = 0;
    s->busy = false;
    s->left = 0;
}

static void xqd_realize(PCIDevice *pdev, Error **errp)
{
    Expeed6XqdState *s = EXPEED6_XQD(pdev);
    if (!s->blk) {
        error_setg(errp, "xqd: no drive");
        return;
    }
    if (!blk_is_inserted(s->blk) || blk_getlength(s->blk) % XQD_SECTOR) {
        error_setg(errp, "xqd: the medium must be a whole number of %d-byte sectors", XQD_SECTOR);
        return;
    }
    pci_config_set_interrupt_pin(pdev->config, 1);
    memory_region_init_io(&s->mmio, OBJECT(s), &xqd_ops, s, "expeed6.xqd", XQD_BAR_SIZE);
    pci_register_bar(pdev, 0, PCI_BASE_ADDRESS_SPACE_MEMORY | PCI_BASE_ADDRESS_MEM_TYPE_64, &s->mmio);
}

static Property xqd_properties[] = {
    DEFINE_PROP_DRIVE("drive", Expeed6XqdState, blk),
    DEFINE_PROP_END_OF_LIST(),
};

static void xqd_class_init(ObjectClass *oc, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(oc);
    PCIDeviceClass *pc = PCI_DEVICE_CLASS(oc);

    pc->realize = xqd_realize;

    pc->vendor_id = 0x104d;
    pc->device_id = 0x0001;
    pc->class_id = PCI_CLASS_STORAGE_OTHER;
    dc->reset = xqd_reset;
    device_class_set_props(dc, xqd_properties);
}

static const TypeInfo xqd_info = {
    .name = TYPE_EXPEED6_XQD,
    .parent = TYPE_PCI_DEVICE,
    .instance_size = sizeof(Expeed6XqdState),
    .class_init = xqd_class_init,
    .interfaces = (InterfaceInfo[]){ { INTERFACE_CONVENTIONAL_PCI_DEVICE }, {} },
};

static void xqd_register_types(void)
{
    type_register_static(&xqd_info);
}

type_init(xqd_register_types)
