# SlipStream CANable 2 monitor bench

MKS CANable V2.0, PB8 RX, PB9 TX. The application sets PB9 high before
transceiver initialization. This cannot control the period before application
startup, USB bootloader behavior, electrical loading or a wiring fault.

- rx1 leaves PB9 disconnected from FDCAN even on M0.
- opt1 enables the FDCAN TX alternate function only on explicit M0 followed by O.
  Either build starts closed, defaults to 500 kbit/s and uses monitoring on O.
  C resets the selection and drops the transmit queue. USB suspend, bus reset
  or disconnect requests a close. A host process exiting by itself may leave
  the USB device powered and configured. Close with C.
- SlipStream listen sends C S6 A0 M1 O. Its read profiles explicitly send M0
  and initiate traffic. Only listen is appropriate for the first receive check.

## Isolated two-node test

Leave the car and OBD harness completely disconnected. Use the CANable and an
ESP32-S3 with a compatible 3.3 V logic CAN transceiver. Use the SlipStream
bench pinout of GPIO5 to TXD, GPIO4 from RXD. Verify the transceiver supply
and enable pins against its part marking. Connect ground, H to H, L to L.
Terminate each physical end once with 120 ohms. With both devices unpowered
check for about 60 ohms across H and L. Remove the CANable termination jumper
again after the bench test. Leave BOOT open in application mode.

The ESP-IDF 5.4.4 project in bench targets esp32s3. Use a spare board, as
installing it replaces the ESP application. Monitor the configured console at
115200 baud. It sends nothing until a key command. Keep other nodes off the bus.

1. With the CANable booted on USB, no software connected, press a. Expect TX
   failure. Repeat with the host listening at 500 kbit/s. No ACK alone cannot
   distinguish missing termination or a disconnected receiver.
2. While listening press r. This sends one TWAI no-ACK frame. Confirm standard
   ID 123, DLC 2, payload A5 5A in the capture. Stop the listener.
3. Positive control on the isolated bench only, opt1 only. Use one serial
   session and send C, S6, A0, M0, O each followed by CR. Press a on the S3.
   Require ACK observed. Send C, O, then a on the S3. Expect failure again.
   Finish with C. Do not rely on a failed transmission without both controls.
4. Repeat after a power cycle. A pass tests ACK behavior at the sampled times.
   It cannot exclude a transient during power sequencing or explain dash lights.

## Reproduction

Based on normaldotcom/canable2-fw 16e7497 with the missing printf files from
b158aa7. Run sh build-monitor.sh and bash tests/run.sh in this git worktree.
The test harness substitutes a mock HAL, compiling the actual parser and mode
logic. tests/image.py checks linked images against the local SlipStream parser.
The original USB build's can_set_silent stored mode at 0x200031b4 from
0x08001636. The zero-state branch of can_enable then stored zero to the same
word at 0x08001442 before initialization. This proves an open-channel mode
override in that image. It does not establish any traffic before O.

The installed opt1 image was read back byte for byte. The original 128 KiB
flash and full readback are stored separately under output/canable-backup.
Keep these private. No changes to option bytes are required.
