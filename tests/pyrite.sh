#!/bin/bash
# Run the linked application in Pyrite. No host serial device is opened.
set -eu
sim=${SIM:-sim}
out=${1:-build/evidence}
mkdir -p "$out"
for test in boot default silent active locked; do
    image=build/opt/canable2-16e7497-opt1.elf
    set --
    case "$test" in
        boot) ;;
        default) set -- --usb $'usb:cdc=O\rV\r';;
        silent) set -- --usb $'usb:cdc=C\rS6\rA0\rM1\rO\rV\r';;
        active|locked)
            if [ "$test" = locked ]; then image=build/rx/canable2-16e7497-rx1.elf; fi
            set -- --usb $'usb:cdc=C\rS6\rA0\rM0\rO\rV\r';;
    esac
    "$sim" STM32G431CB run --elf "$image" --timeout 0.55 --on-fault stop \
        --record "$out/$test" --trace-symbol CDC_Receive_FS --trace-symbol slcan_parse_str --trace-symbol can_init --trace-symbol usb_init \
        --trace-symbol can_enable --trace-symbol can_set_silent --trace-symbol HAL_FDCAN_Start \
        --trace-memory 0x48000400:4 --trace-memory 0x48000418:4 \
        --trace-memory 0x40006418:4 --trace-memory 0x400064cc:4 \
        "$@" > "$out/$test.log" 2>&1 || { tail -10 "$out/$test.log"; exit 1; }
done
python3 tests/check_trace.py "$out"
