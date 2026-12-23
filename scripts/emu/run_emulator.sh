#!/usr/bin/env bash
# Copyright (c) 2026 Arne Baeyens
# This work is licensed under the terms of the GNU GPL, version 2 or later.
# See the COPYING file in the top-level directory.
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Boot the emulator from a given master flash image, ready for manual interaction.
#
# Usage:
#
#   FLASH=path scripts/emu/run_emulator.sh [gtk|vnc=:N|none] [OUTDIR] [drive_poweron.py args...]
#
# Set FLASH to the image the master Expeed should boot from.
# One can create one by dumping a camera's full NOR (using programs/flash_dump, FLASHMAS.BIN)
# or composing one using make_flash_image.py.
#
# Environment variables:
#   FLASH          the master flash image to boot (required)
#   DIAL           the mode dial position: 00 P, 01 S, 02 A, 03 M (default), 04-06 U1-U3
#   NEF            the raw picture the sensor sees
#   SLAVE          whether to boot the slave Expeed too, from image out/eg1850_sla_01700 (default 1)
#   CARD           whether to provide an XQD card (default 1)
#   REC            whether to enable the movie recording hardware (default 0, needs CARD=1)
#   VTIME          the icount shift (default 1 with the slave, 3 without)
#   HANDOVER       duration in virtual seconds before the window's keys are handed over (default 12)
#   SAPP           filepath to a SAPP*.BIN file to ask the DSC BootLoader to load and execute
#                  (puts SAPP.BIN on an XQD card and emulates the button combination)

set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
DISPLAY_ARG="${1:-gtk}"
OUT="${2:-$ROOT/out/run_emulator}"
shift $(( $# > 2 ? 2 : $# ))
mkdir -p "$OUT"
cd "$ROOT"

# The flash image the machine boots
if [ -z "${FLASH:-}" ]; then
    echo "run_emulator.sh: FLASH=path names the flash image to boot (see the top of this script)" >&2
    exit 1
fi
if [ ! -f "$FLASH" ] || [ "$(stat -c%s "$FLASH")" != $((0x4000000)) ]; then
    echo "run_emulator.sh: FLASH=$FLASH is not a 64 MB flash image" >&2
    exit 1
fi
export Z6II_FLASH="$FLASH"

# master Expeed serial console
export EXPEED_UART="${EXPEED_UART:-$OUT/console.txt}"

if [ -n "${SAPP:-}" ]; then
    [ "${CARD:-1}" = 1 ] || { echo "run_emulator.sh: SAPP needs the card (CARD=1)" >&2; exit 1; }
    if [ ! -f "$SAPP" ]; then
        echo "run_emulator.sh: no program at SAPP=$SAPP" >&2
        exit 1
    fi
    if [ "$(head -c 8 "$FLASH" | od -An -tx4 | tr -d ' \n')" = e51ff00410020000 ]; then
        echo "run_emulator.sh: FLASH=$FLASH has the stand-in bootloader," \
            "which never loads a SAPP.BIN" >&2
        exit 1
    fi
    # create XQD card containing SAPP.BIN
    python3 "$HERE/make_card_image.py" "$OUT/sapp_card.img" --size-mb 256 --sector-size 2048 >/dev/null
    mcopy -i "$OUT/sapp_card.img@@4194304" "$SAPP" ::SAPP.BIN
    # and ask to emulate the button combination press
    export Z6II_SAPP_BUTTONS=1 Z6II_CARD_TYPE=xqd
fi

# The status fields the mock Ex MCU reports in every status block: the standby inhibit, and the mode dial
STATUS_FIELDS=(0x39=01 "0x0f=${DIAL:-03}")
FIELD_ARGS=()
STATUS_ARGS=()
for f in "${STATUS_FIELDS[@]}"; do FIELD_ARGS+=(--field "$f"); STATUS_ARGS+=(--status-field "$f"); done
python3 "$HERE/exmcu_replies.py" "$OUT/exmcu" "${FIELD_ARGS[@]}"
export Z6II_EXMCU_REPLY_DIR="${Z6II_EXMCU_REPLY_DIR:-$OUT/exmcu}"

# The scene the front end makes every raw frame from
NEF="${NEF:-sample_pictures/canoe.NEF}"
if [ ! -f "$NEF" ]; then
    echo "run_emulator.sh: no picture at NEF=$NEF -- fetch the sample with sample_pictures/fetch_pictures.sh" >&2
    exit 1
fi
SCENE="out/scene_$(basename "$NEF" .NEF).bin"
if [ ! -f "$SCENE" ]; then
    python3 scripts/fe_raw.py --scene "$NEF" "$SCENE.tmp" >/dev/null && mv "$SCENE.tmp" "$SCENE"
fi
export EXPEED_SCENE="$SCENE"
Z6II_SENSOR_EXPOSURE="$(exiftool -s3 -ExposureTime -ISO "$NEF" |
    python3 -c 'import sys; from fractions import Fraction as F; t, iso = sys.stdin.read().split(); print(f"{float(F(t)):g},{iso}")')"
export Z6II_SENSOR_EXPOSURE

VTIME_DEFAULT=3
SLAVE_DEFAULT=1
[ "${REC:-0}" = 1 ] && SLAVE_DEFAULT=0
if [ "${SLAVE:-$SLAVE_DEFAULT}" = 1 ]; then
    if [ ! -f out/eg1850_sla_01700 ]; then
        echo "run_emulator.sh: no slave image at out/eg1850_sla_01700 -- run scripts/unpack_fw_update.py Z6_2_0170.bin" >&2
        echo "  (or SLAVE=0)" >&2
        exit 1
    fi
    python3 scripts/make_flash_image.py --image out/eg1850_sla_01700 -o "$OUT/flash_sla.img" >/dev/null
    # with the slave, the machine also runs the DualEngine data link,
    # the slave's PCIe link to the SD host and its card-subsystem power-good loop
    export Z6II_SLAVE="$OUT/flash_sla.img"
    VTIME_DEFAULT=1
fi
VTIME="${VTIME:-$VTIME_DEFAULT}"
if [ -n "${SAPP:-}" ]; then
    export Z6II_CARD="$OUT/sapp_card.img"
elif [ "${CARD:-1}" = 1 ]; then
    [ -f "$OUT/card.img" ] ||
        python3 scripts/emu/make_card_image.py "$OUT/card.img" >/dev/null
    export Z6II_CARD="$OUT/card.img"
fi
if [ "${REC:-0}" = 1 ]; then
    [ "${CARD:-1}" = 1 ] || { echo "run_emulator.sh: REC=1 needs the card (CARD=1)" >&2; exit 1; }
    export EXPEED_H264=fe EXPEED_H264_ENCODE=1
fi
# the IIP pixel output for stills and movies
export EXPEED_IIP_PIXELS=1
REL_ARGS=(--exmcu-frame 7:1:0x0a:18:0x04=1a08120c0000)
INTERACTIVE=()
[ "$DISPLAY_ARG" = none ] || INTERACTIVE=(--interactive "$DISPLAY_ARG")

python3 "$HERE/drive_poweron.py" \
    --exmcu-frame "13:0x91:0x10:6:0x04=01+0x09=01+0x0c=00" \
    --exmcu-frame "1:3:0x6a:10:0x0f=01+0x1c=02+0x68=02" \
    --exmcu-frame "16:1:0x5c:6:0x04=01+0x0c=34000000+0x10=34000000+0x14=10000000" \
    --exmcu-frame "9:6:5:11+2" --exmcu-frame "9:1:5:11.3+2" --exmcu-frame "9:3:4:11.6+2" \
    --pid-file "$OUT/qemu.pid" --shot-dir "$OUT" \
    --settle "${HANDOVER:-12}" --vtime "$VTIME" ${INTERACTIVE[@]+"${INTERACTIVE[@]}"} \
    "${REL_ARGS[@]}" "${STATUS_ARGS[@]}" "$@" 2>&1 |
    if [ ${#INTERACTIVE[@]} -gt 0 ]; then tee "$OUT/run.txt"; else cat > "$OUT/run.txt"; fi
