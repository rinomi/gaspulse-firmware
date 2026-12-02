#!/bin/bash
set -euo pipefail

cd "$(dirname "$0")/.."
toolchain="$HOME/.local/opt/xpack-riscv-none-elf-gcc-13.2.0-2/bin"
cc="$toolchain/riscv-none-elf-gcc"
objcopy="$toolchain/riscv-none-elf-objcopy"
size="$toolchain/riscv-none-elf-size"

mkdir -p obj/build
flags=(
  -march=rv32imac_zicsr_zifencei -mabi=ilp32 -mcmodel=medany
  -msmall-data-limit=8 -mno-save-restore -Os -fsigned-char
  -ffunction-sections -fdata-sections -fno-common -g
  -DCLK_OSC32K=2 -DINT_SOFT
  -IStartup -IAPP/include -IProfile/include -IStdPeriphDriver/inc
  -IHAL/include -ILd -ILIB -IRVMSIS
)
objects=()
while IFS= read -r source; do
  object="obj/build/${source//\//_}.o"
  "$cc" "${flags[@]}" -c "$source" -o "$object"
  objects+=("$object")
done < <(find APP HAL Profile StdPeriphDriver Startup LIB RVMSIS -type f \
         \( -name '*.c' -o -name '*.S' \) | LC_ALL=C sort)

"$cc" "${flags[@]}" -nostartfiles --specs=nano.specs --specs=nosys.specs \
  -T Ld/Link.ld -Wl,--gc-sections -Wl,--print-memory-usage \
  -Wl,-Map=obj/Broadcaster.map -LLIB -LStdPeriphDriver \
  -o obj/Broadcaster.elf "${objects[@]}" \
  -Wl,--start-group -lISP592 -lCH59xBLE -lm -lc -lgcc -Wl,--end-group
"$objcopy" -O ihex obj/Broadcaster.elf obj/Broadcaster.hex
"$size" obj/Broadcaster.elf
python3 tools/make_ota_images.py
