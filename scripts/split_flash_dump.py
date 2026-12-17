#!/usr/bin/env python3
# Copyright (c) 2026 Arne Baeyens
# This work is licensed under the terms of the GNU GPL, version 2 or later.
# See the COPYING file in the top-level directory.
# SPDX-License-Identifier: GPL-2.0-or-later
"""Split a dump of a Z 6II's master NOR flash (FLASHMAS.BIN) into its three parts.

The parts go next to the dump.
Names, origin address ranges and descriptions:

  bootloader.bin  0x0       - 0x20000    the DSC BootLoader
  firmware.bin    0x20000   - 0x2960000  the firmware image (including empty flash after it)
  params.bin      0x2960000 - 0x4000000  the parameter area (calibration, settings, etc.)

Example usage:
  python3 scripts/split_flash_dump.py out/mycam/FLASHMAS.BIN

Intended to work with the Z 6II firmware version 1.70.
May work on other models and versions after adjusting the addresses.

Related tools:
  - programs/flash_dump: camera executable that dumps the master NOR flash as FLASHMAS.BIN
  - make_flash_image.py: puts these three parts back together
"""
import argparse
import hashlib
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import known_hashes  # noqa: E402

FLASH_SIZE = 0x4000000  # 64 MB (if it's not 64 MB, then probably our addresses are wrong too)
IMAGE_OFF = 0x20000  # the firmware image's load base 0x10020000 in the flash
PARAMS_OFF = 0x2960000  # address of the first parameter bank
PARTS = (
    ("bootloader.bin", 0, IMAGE_OFF),
    ("firmware.bin", IMAGE_OFF, PARAMS_OFF),
    ("params.bin", PARAMS_OFF, FLASH_SIZE),
)
VERSION_OFF = 0x20  # address of the version string in the image


def report(dump):
    """Report what `dump` holds."""
    version = dump[IMAGE_OFF + VERSION_OFF : IMAGE_OFF + VERSION_OFF + 16].split(b"\x00")[0]
    lines = [f"firmware version string: {version.decode('ascii', 'replace')}"]

    boot = hashlib.sha256(dump[:IMAGE_OFF]).hexdigest()
    found = [
        f"{model} {name}"
        for model, loaders in known_hashes.FLASH_BOOTLOADER.items()
        for name, sha in loaders.items()
        if sha == boot
    ]
    lines.append(f"bootloader: {', '.join(found) or f'unknown (sha256 {boot})'}")

    firmware = [
        f"{model} {name}"
        for model, images in known_hashes.FLASH_FIRMWARE.items()
        for name, (length, sha) in images.items()
        if hashlib.sha256(dump[IMAGE_OFF : IMAGE_OFF + length - 2]).hexdigest() == sha
    ]
    lines.append(f"firmware: {', '.join(firmware) or 'unknown'}")
    return lines


def split(path):
    """Write the parts of the dump next to the source file in `path` and returns their paths."""
    # open and verify source file size
    with open(path, "rb") as f:
        dump = f.read()
    if len(dump) != FLASH_SIZE:
        sys.exit(f"{path} has {len(dump):#x} bytes while expected {FLASH_SIZE:#x}")
    # run analyzer
    for line in report(dump):
        print(f"{path}: {line}")
    # for each part: extract, save and print log
    out = []
    for name, lo, hi in PARTS:
        part = os.path.join(os.path.dirname(os.path.abspath(path)), name)
        with open(part, "wb") as f:
            f.write(dump[lo:hi])
        out.append(part)
        print(f"{part}: flash {lo:#09x}-{hi:#09x}")
    return out


def main():
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("dump", help="the full flash dump (FLASHMAS.BIN)")
    split(ap.parse_args().dump)


if __name__ == "__main__":
    main()
