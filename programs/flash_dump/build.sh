#!/usr/bin/env bash
# Build flash_dump into a flat, position-independent blob for the Z 6II master.
#   programs/flash_dump/build.sh            # -> out/flash_dump/flash_dump.bin
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
OUT="$ROOT/out/flash_dump"
mkdir -p "$OUT"
NAME=flash_dump
B="$(mktemp -d "$OUT/.build.XXXXXX")"
trap 'rm -rf "$B"' EXIT
arm-none-eabi-gcc -mthumb -mcpu=cortex-a7 -O2 -ffreestanding -nostdlib -fno-pic -fno-pie \
    -fno-jump-tables -fno-tree-switch-conversion \
    -Wall -Wextra -Werror -fno-stack-protector \
    -T "$HERE/link.ld" "$HERE/flash_dump.c" -o "$B/$NAME.elf"
arm-none-eabi-objcopy -O binary "$B/$NAME.elf" "$B/$NAME.bin"
if arm-none-eabi-readelf -r "$B/$NAME.elf" | grep -q 'R_ARM'; then
    echo "ERROR: relocations -- not position-independent" >&2
    exit 1
fi
if arm-none-eabi-objdump -D "$B/$NAME.elf" | grep -iE '\.word\s+0xd04c|movt.*0xd04c|#53324' >&2; then
    echo "ERROR: flash_dump refers to its own link address -- not position-independent" >&2
    exit 1
fi
echo "built $OUT/$NAME.bin ($(stat -c%s "$B/$NAME.bin") bytes)," \
    "sha256 $(sha256sum "$B/$NAME.bin" | cut -c1-16)"
python3 - "$B/$NAME.elf" <<'PY'
import re, subprocess, sys
elf = sys.argv[1]
nm = dict(l.split()[2::-2] for l in subprocess.run(["arm-none-eabi-nm", elf], capture_output=True, text=True).stdout.splitlines())
dis = subprocess.run(["arm-none-eabi-objdump", "-d", elf], capture_output=True, text=True).stdout
dis = dis[dis.index("<z6ii_entry>:"):]
m = re.search(r"^ *([0-9a-f]+):\s+[0-9a-f ]+\s+(addw|subw|add|adr(?:\.w)?)\s+(r\d+), (pc), #(\d+)", dis, re.M)
if not m:
    sys.exit("ERROR: no PC-relative ADR for task_body found in _start")
pc = (int(m.group(1), 16) + 4) & ~3
target = pc - int(m.group(5)) if m.group(2) == "subw" else pc + int(m.group(5))
if int(nm["_start"], 16) != 0xD04C0000:
    sys.exit(f"ERROR: _start is at {nm['_start']}, not at the start of the blob")
if target & ~1 != int(nm["task_body"], 16):
    sys.exit(f"ERROR: _start's ADR gives {target:#x}, task_body is at {nm['task_body']}")
PY
mv -f "$B/$NAME.elf" "$OUT/$NAME.elf"
mv -f "$B/$NAME.bin" "$OUT/$NAME.bin"
