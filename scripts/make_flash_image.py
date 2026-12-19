#!/usr/bin/env python3
# Copyright (c) 2026 Arne Baeyens
# This work is licensed under the terms of the GNU GPL, version 2 or later.
# See the COPYING file in the top-level directory.
# SPDX-License-Identifier: GPL-2.0-or-later
"""Assemble a flash image to boot the emulator with (Z6II_FLASH, Z6II_SLAVE).

The produced image consists of a bootloader (128 kB),
the actual firmware (several MB)
and, in case of the master image, several parameter banks
which contain fixed settings, factory calibration and user settings.

Concerning the bootloader (--bootloader),
provide one (e.g. dumped from a real camera), or omit to use the stand-in bootloader
(= one instruction to jump directly to the image base).

Select the firmware image (required) with --image.

For the parameter banks, preferably use a camera dump file (`--params`)
because the Nikon firmware is rather sensitive to the exact contents.
Alternatively, run with `--synthetic-banks` to use replacement content instead
(should be sufficient to get the emulator to live view).

Concerning the user settings,
use a particular user setting dump, like `--settings-dump`,
and overlay it with key-value pairs like `--setting 0x1701=3`.
Or erase them with `--erase-settings` (so the firmware will boot with defaults).

Finally, to build a slave image, omit both `--params` and `--synthetic-banks`.

Example usages:
  python3 scripts/make_flash_image.py --image out/eg1850_mas_01700 -o out/flash.img \\
      --synthetic-banks --settings-dump out/default_settings_store.bin --setting 0x1701=3
  python3 scripts/make_flash_image.py --image out/eg1850_sla_01700 -o out/flash_sla.img
"""
import argparse
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import settings_region  # noqa: E402
import synth_param_banks  # noqa: E402
from param_flash import Layout  # noqa: E402

FLASH_BASE, FLASH_SIZE = 0x10000000, 0x04000000
IMAGE_ADDR = 0x10020000  # the firmware image's load base
PARAMS_ADDR = 0x12960000  # address of the first parameter area
# Bootloader stand-in: ldr pc, [pc, #-4] to IMAGE_ADDR (sits by definition at FLASH_BASE)
BOOT_STUB = struct.pack("<II", 0xE51FF004, IMAGE_ADDR)


def assemble(out_path, image, banks, boot=BOOT_STUB):
    """Assemble a flash image from several parts and write to a sparse file

    Write `boot` at the flash start (0x0), `image` at `IMAGE_ADDR - FLASH_BASE`,
    and each of `banks` {address: bytes} at its address minus FLASH_BASE.
    """
    max_bootloader_size = IMAGE_ADDR - FLASH_BASE
    if len(boot) > max_bootloader_size:
        sys.exit(
            f"bootloader is {len(boot):#x} bytes while must be <={max_bootloader_size:#x} bytes"
        )
    parts = {FLASH_BASE: boot, IMAGE_ADDR: image, **banks}
    with open(out_path, "wb") as f:
        f.truncate(FLASH_SIZE)
        for addr in sorted(parts):
            data = parts[addr]
            if not (FLASH_BASE <= addr and addr + len(data) <= FLASH_BASE + FLASH_SIZE):
                sys.exit(f"{addr:#x}+{len(data):#x} is outside the flash")
            f.seek(addr - FLASH_BASE)
            f.write(data)


def read_boot(path):
    """Read bootloader in from a dump of it"""
    with open(path, "rb") as f:
        return f.read()


def main():
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("--image", required=True, help="the firmware image (unpack_fw_update.py)")
    ap.add_argument("-o", "--out", required=True, help="the flash image to write")
    ap.add_argument(
        "--params",
        metavar="FILE",
        help=f"use this file as parameter area, "
        f"should be {FLASH_BASE + FLASH_SIZE - PARAMS_ADDR:#x} bytes ",
    )
    ap.add_argument(
        "--synthetic-banks",
        action="store_true",
        help="use synthetic parameter banks as parameter area (omit for the slave image)",
    )
    ap.add_argument(
        "--settings-dump",
        metavar="DUMP",
        help="write the user settings region (0x0f) from this settings-store dump (default_settings.py)",
    )
    ap.add_argument(
        "--setting",
        action="append",
        default=[],
        metavar="KEY=VALUE",
        help="with --settings-dump: store VALUE in InfoData key KEY first (repeatable; KEY=hex:BYTES "
        "for a cell wider than a word)",
    )
    ap.add_argument(
        "--erase-settings",
        action="store_true",
        help="erase the user setting regions (holders 15 A and B)",
    )
    ap.add_argument(
        "--bootloader",
        metavar="DUMP",
        help="bootloader dump file (default: jump to the image)",
    )
    a = ap.parse_args()
    if a.params and a.synthetic_banks:
        sys.exit("--params and --synthetic-banks exclude each other")
    if a.setting and not a.settings_dump:
        sys.exit("--setting needs --settings-dump")
    if a.settings_dump and a.erase_settings:
        sys.exit("--settings-dump and --erase-settings exclude each other")
    if (a.settings_dump or a.erase_settings) and not (a.params or a.synthetic_banks):
        sys.exit("--settings-dump and --erase-settings need --params or --synthetic-banks")

    with open(a.image, "rb") as f:
        image = f.read()
    params = None
    if a.params:
        with open(a.params, "rb") as f:
            params = bytearray(f.read())
        size = FLASH_BASE + FLASH_SIZE - PARAMS_ADDR
        if len(params) != size:
            sys.exit(f"{a.params}: {len(params):#x} bytes, the parameter area is {size:#x}")
    banks = {}
    if a.params or a.synthetic_banks:
        try:
            layout = Layout.from_image(image)
            lowest = min(b.base for b in layout.banks())
            if params is not None and lowest != PARAMS_ADDR:
                raise ValueError(
                    f"the lowest bank is at {lowest:#x}, the parameter area at {PARAMS_ADDR:#x}"
                )
            journal = {}
            if a.settings_dump:
                with open(a.settings_dump, "rb") as f:
                    store = f.read()
                settings = [settings_region.parse_setting(t) for t in a.setting]
                journal = settings_region.journal(layout, image, store, settings)
            elif a.erase_settings:
                journal = settings_region.erased(layout)
            if params is not None:
                for base, content in journal.items():
                    params[base - PARAMS_ADDR : base - PARAMS_ADDR + len(content)] = content
                banks = {PARAMS_ADDR: bytes(params)}
            else:
                flash = synth_param_banks.flash(layout)
                for base, content in journal.items():
                    flash.put_bank(base, content)
                banks = flash.images()
        except ValueError as e:
            sys.exit(f"{a.image}: {e}")
    boot = read_boot(a.bootloader) if a.bootloader else BOOT_STUB
    what = f"the parameter area of {a.params}" if params is not None else f"{len(banks)} banks"
    assemble(a.out, image, banks, boot)
    erased = ", the settings erased" if a.erase_settings else ""
    print(f"{a.out}: the image and {what}{erased}" + "".join(f", {t}" for t in a.setting))


if __name__ == "__main__":
    main()
