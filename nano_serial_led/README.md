# Nano serial LED test

This is the first, safe milestone for the watchdog rewrite. It controls only
the Arduino Nano's built-in LED (`LED_BUILTIN`, normally pin D13). It does not
control the watchdog board, a relay, reset, power, the PC LED, or temperature.

## Upload from a development computer

1. Connect one Nano by USB.
2. In Arduino IDE, open `nano_serial_led/nano_serial_led.ino`.
3. Select **Tools > Board > Arduino AVR Boards > Arduino Nano**.
4. Select the Nano's port under **Tools > Port**.
5. For older clone Nanos, select **Tools > Processor > ATmega328P (Old Bootloader)**.
6. Click **Upload**.

After upload, open the Arduino Serial Monitor at **115200 baud** and set its
line ending to **Newline**. The board should print:

```text
READY nano_serial_led v1
```

Try these commands, one at a time:

```text
PING
LED ON
STATUS
LED OFF
LED TOGGLE
```

Each command must end with a newline. Expected replies include `PONG`,
`OK LED ON`, and `STATUS LED ON`.

## Why this protocol is intentionally simple

USB provides a serial connection between the RockPro64 and the Nano. The
RockPro64 writes an ASCII command followed by `\n`; the Nano replies with one
ASCII line. A newline defines the command boundary, avoiding the timeout-based
reading used by the legacy firmware.
