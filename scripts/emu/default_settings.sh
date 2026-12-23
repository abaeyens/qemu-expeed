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
#   [FLASH=path] scripts/emu/default_settings.sh [OUTFILE]      # default: out/default_settings_store.bin
#
# Set FLASH to the image the emulator should boot from
# (for example, created with programs/flash_dump, FLASHMAS.BIN),
# in this case this script will temporarily copy that flash,
# erase any present user settings and boot from that.
# Note: the generated settings depend slightly on body-specific parameters.
# If FLASH is not set, boots from a temporary flash image constructed from
# an extracted master firmware (out/eg1850_mas_01700) with synthetic parameter banks.
#
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
cd "$ROOT"
OUTFILE="${1:-out/default_settings_store.bin}"
if [ -n "${FLASH:-}" ] && [ ! -f "$FLASH" ]; then
    echo "default_settings.sh: no flash dump at FLASH=$FLASH" >&2
    exit 1
fi
mkdir -p "$(dirname "$OUTFILE")"
WORK="$(mktemp -d -t default_settings.XXXXXX)"
trap 'if [ $? = 0 ]; then rm -rf "$WORK"; else echo "default_settings.sh: kept $WORK" >&2; fi' EXIT

if [ -n "${FLASH:-}" ]; then
    # the dump's parts: its bootloader, firmware image and parameter area
    ln -s "$(realpath "$FLASH")" "$WORK/FLASHMAS.BIN"
    python3 scripts/split_flash_dump.py "$WORK/FLASHMAS.BIN" > "$WORK/split.txt"
    if ! grep -q ": firmware: Z_6II 1.70$" "$WORK/split.txt"; then
        echo "default_settings.sh: warning: $FLASH does not hold Z 6II firmware 1.70" >&2
    fi
    IMAGE_ARGS=(--bootloader "$WORK/bootloader.bin" --image "$WORK/firmware.bin" --params "$WORK/params.bin")
else
    if [ ! -f out/eg1850_mas_01700 ]; then
        echo "default_settings.sh: no firmware image at out/eg1850_mas_01700 -- run scripts/unpack_fw_update.py Z6_2_0170.bin" >&2
        echo "  (or FLASH=path, a camera's flash dump)" >&2
        exit 1
    fi
    IMAGE_ARGS=(--image out/eg1850_mas_01700 --synthetic-banks)
fi
python3 scripts/make_flash_image.py "${IMAGE_ARGS[@]}" --erase-settings -o "$WORK/flash.img" >/dev/null
FLASH="$WORK/flash.img" DIAL=01 SLAVE=0 CARD=0 "$HERE/run_emulator.sh" none "$WORK" \
    --exit-if-fails-to-idle --snap "20:0xc253d000:0x6c000:$WORK/store.bin" >/dev/null
if [ ! -s "$WORK/store.bin" ]; then
    echo "default_settings.sh: the dump was not written; see $WORK/run.txt" >&2
    exit 1
fi
mv "$WORK/store.bin" "$OUTFILE"
echo "wrote $OUTFILE"
