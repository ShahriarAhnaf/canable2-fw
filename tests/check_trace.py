"""Check the recorded CANable register writes and command-path entry points."""
import json
import re
import sys
from pathlib import Path


def check(name, log):
    def need(ok, reason):
        if not ok:
            raise SystemExit(f"{name}: {reason}")

    def hits(symbol):
        return log.count(f"(TRACE) {symbol} ")

    def writes(address):
        return [int(value, 16) for value in re.findall(
            rf"\(MEM\).*?write addr=0x{address:08x} .*?value=0x([\da-f]+)", log)]

    active = name == "active"
    boot = name == "boot"
    for symbol in ("can_init", "usb_init"):
        need(hits(symbol) == 1, f"expected one {symbol} entry")
    modes = [(word >> 18) & 3 for word in writes(0x48000400)]
    latch = writes(0x48000418)
    need(any(word & 512 for word in latch), "no PB9 high request")
    need(not any(word & (512 << 16) for word in latch), "PB9 reset requested")
    need(modes and modes[-1] == (2 if active else 1), "unexpected PB9 mode")
    need(active or 2 not in modes, "TX alternate function selected")
    need(not writes(0x400064cc), "FDCAN TX requested")
    need(hits("can_set_silent") == int(name not in ("boot", "default")), "mode selection")
    for symbol in ("can_enable", "HAL_FDCAN_Start"):
        need(hits(symbol) == int(not boot), f"unexpected {symbol} count")
    cccr = writes(0x40006418)
    if boot:
        need(not cccr, "controller configured before open")
    else:
        need(cccr and not cccr[-1] & 1, "no FDCAN start request")
        need(bool(cccr[-1] & 32) == (not active), "unexpected MON setting")



if __name__ == "__main__":
    for case in ("boot", "default", "silent", "active", "locked"):
        check(case, (Path(sys.argv[1]) / (case + ".log")).read_text())
        if case != "boot":
            reply = Path(sys.argv[1]) / case / "uart.jsonl"
            text = "".join(json.loads(line)["text"] for line in reply.read_text().splitlines())
            version = "rx1" if case == "locked" else "opt1"
            if f"16e7497-{version} github.com/normaldotcom/canable2-fw.git" not in text:
                raise SystemExit(f"{case}: missing firmware version over USB")
        print(f"{case}: PASS")
