# CANable 2.0 Firmware for SlipStream

This repository contains sources for the slcan CANable 2.0 firmware. This firmware implements non-standard slcan commands to support CANFD messaging alongside a LAWICEL-style command set.

Both images start with CAN closed at 500 kbit/s. Opening defaults to bus
monitoring with PB9 held recessive. The opt-in image accepts an explicit
`M0` before `O` for active use. The receive-only image keeps TX disconnected
even after `M0`. Closing the channel resets the selection.

## Supported Commands

- `O` - Open channel 
- `C` - Close channel 
- `S0` - Set nominal bitrate to 10k
- `S1` - Set nominal bitrate to 20k
- `S2` - Set nominal bitrate to 50k
- `S3` - Set nominal bitrate to 100k
- `S4` - Set nominal bitrate to 125k
- `S5` - Set nominal bitrate to 250k
- `S6` - Set nominal bitrate to 500k
- `S7` - Set nominal bitrate to 750k
- `S8` - Set nominal bitrate to 1M
- `S9` - Set nominal bitrate to 83.3k
- `Y2` - Set data bitrate to 2M (CANFD only) (default)
- `Y5` - Set data bitrate to 5M (CANFD only)
- `M0` - Request normal mode on the opt-in image
- `M1` - Select silent mode (default)
- `A0` - Disable automatic retransmission (default)
- `A1` - Enable automatic retransmission
- `tIIILDD...` - Transmit data frame (Standard ID) [ID, length, data]
- `TIIIIIIIILDD...` - Transmit data frame (Extended ID) [ID, length, data]
- `RIIIIIIIIL` - Transmit remote frame (Extended ID) [ID, length]
- `rIIIL` - Transmit remote frame (Standard ID) [ID, length]
- `dIIILDD...` - Transmit CAN FD standard ID (no BRS) [ID, length]
- `DIIIIIIIILDD...` - Transmit CAN FD extended ID (no BRS) [ID, length]
- `bIIILDD...` - Transmit CAN FD BRS standard ID [ID, length]
- `BIIIIIIIILDD...` - Transmit CAN FD extended ID [ID, length]

- `V` - Returns firmware version and remote path as a string
- `E` - Returns error register

Note: CANFD message lengths are as follows (expressed in hexadecimal):
- `0-8`: Same as standard CAN
- `9`: Length = 12
- `A`: Length = 16
- `B`: Length = 20
- `C`: Length = 24
- `D`: Length = 32
- `E`: Length = 48
- `F`: Length = 64

Note: Channel configuration commands must be sent before opening the channel. The channel must be opened before transmitting frames.

This firmware currently does not provide any ACK/NACK feedback for serial commands.

## Building

Use Arm GNU Toolchain with `arm-none-eabi-gcc` on PATH. Run
`sh build-monitor.sh` from the repository root. The results are in
`build/rx` (receive only) and `build/opt` (explicit opt-in).
The version string retains the upstream origin for existing SlipStream
clients. Run `bash tests/run.sh` on macOS for the mock HAL tests.

See [the isolated bench procedure](BENCH.md) before connecting hardware.
For the MKS board disconnect CAN and USB, fit only BOOT, then connect USB
and verify the expected STM32 DFU device. Back up the installed application
before any write. Verify readback before unplugging USB and removing BOOT.

## License

See LICENSE.md

## Pyrite regression

This optional test uses [Simantic](https://simantic.com/)'s Pyrite simulator
to run the compiled firmware on a virtual STM32G431CB with a simulated USB CDC host.

Run `bash tests/pyrite.sh` after building both images. Set `SIM` to the path
of the Pyrite CLI if needed. No physical adapter is accessed. Allow 550 ms of
virtual time per case so the two startup LED blinks finish before checking
the commands. Inspect `build/evidence` for traces and run records.

| Case | USB selection | Expected controller and TX pin |
| --- | --- | --- |
| boot | No host | Closed, PB9 high |
| default | O | Monitoring, PB9 high |
| silent | M1 then O | Monitoring, PB9 high |
| active | M0 then O | Normal, PB9 alternate function |
| locked | M0 then O on rx1 | Monitoring, PB9 high |

The checks cover control register writes, pin configuration and USB version
replies. They do not measure bus ACKs, transceiver power-up or physical wiring.
