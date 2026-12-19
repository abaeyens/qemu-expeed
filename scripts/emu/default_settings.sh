#!/usr/bin/env bash
# Copyright (c) 2026 Arne Baeyens
# This work is licensed under the terms of the GNU GPL, version 2 or later.
# See the COPYING file in the top-level directory.
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Make out/default_settings_store.bin, usable with make_flash_image.py
#
# The Nikon firmware stores user settings towards the end of the master flash image,
# in holder banks 15 A or B (0x40000 bytes at 0x12e00000 or 0x131e0000).
# This makes settings like ISO, button mappings etc. persist between reboots.
# If that flash area is empty (or reads as inconsistent),
# the Nikon firmware default-constructs these settings
# and keeps them in RAM (0x6c000 bytes at 0xc253d000).
# This script runs the emulator, lets the firmware default-construct
# the settings, and then dumps that RAM area to OUTFILE
# so you can subsequently boot the emulator with these default settings,
# optionally with some values modified (see make_flash_image.py).
# Currently only tested with Z 6II firmware version 1.70.
#
# Usage:
#
#   scripts/emu/default_settings.sh [OUTFILE]      # default: out/default_settings_store.bin
#
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
cd "$ROOT"
OUTFILE="${1:-out/default_settings_store.bin}"
mkdir -p "$(dirname "$OUTFILE")" out/default_boot
if [ ! -f out/eg1850_mas_01700 ]; then
    echo "default_settings.sh: no firmware image at out/eg1850_mas_01700 -- run scripts/unpack_fw_update.py Z6_2_0170.bin" >&2
    exit 1
fi
python3 scripts/make_flash_image.py --image out/eg1850_mas_01700 -o out/default_boot/flash.img --synthetic-banks >/dev/null
rm -f "$OUTFILE.tmp"
FLASH=out/default_boot/flash.img DIAL=01 SLAVE=0 CARD=0 "$HERE/run_emulator.sh" none out/default_boot \
    --snap "20:0xc253d000:0x6c000:$OUTFILE.tmp" >/dev/null
if [ ! -s "$OUTFILE.tmp" ]; then
    echo "default_settings.sh: the dump was not written; see out/default_boot/run.txt" >&2
    exit 1
fi
mv "$OUTFILE.tmp" "$OUTFILE"
echo "wrote $OUTFILE"
