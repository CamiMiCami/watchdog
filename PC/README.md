# PC watchdog test controller

This folder is the Linux-PC test for the Arduino Nanos watchdog
boards. It deliberately starts without HTTP, MongoDB, FTP, or firmware update
support: the first goal is reliable USB serial communication 
with one Nano or multiple nanos.

## Build on Linux

```bash
cmake -S PC -B PC/build
cmake --build PC/build
./PC/build/pc_watchdog_test
```

The current executable is only a placeholder. The next step is implementing
the `SerialNano` module and testing `PING`/`STATUS` with one Nano.

## Configuration

`config/devices.ini` will then map logical PC IDs to persistent Linux
device paths. Do not use `/dev/ttyUSB0` as a long-term mapping: it can change
after a reconnect.

## Plan

| Milestone | Result                                               | Main C++ lesson                     |
|---|------------------------------------------------------|-------------------------------------|
| 0 | PC project builds in CLion                           | CMake target                        |
| 1 | Program accepts `<serial-device>`                    | `main`, arguments, exit codes       |
| 2 | Program rejects a nonexistent path                   | `std::filesystem`, error handling   |
| 3 | A `SerialNano` object stores one device path         | headers, `.cpp` files, classes      |
| 4 | On Arch: open and close one serial device            | Linux file descriptors, RAII        |
| 5 | Send and receive newline-terminated lines            | buffers, timeouts, serial protocol  |
| 6 | Safe Nano test: `PING` and `STATUS`                  | command/response validation         |
| 7 | Load logical PC-to-device mappings                   | configuration parsing               |
| 8 | Identify each Nano before control                    | safe mapping, identity verification |
| 9 | Discover and monitor multiple Nanos                  | collections, polling, state         |
| 10 | Add relay commands with safety rules                 | state machines, audit/logging       |
| 11 | Optional (from me?) remote API and history | HTTP/database: only if needed       |
