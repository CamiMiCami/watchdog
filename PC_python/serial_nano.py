import time
import serial

class SerialNano:
    def __init__(self, device_path: str):
        self.device_path = device_path
        self._connection: serial.Serial | None = None

    def open(self):
        if self._connection is not None:
            return

        self._connection = serial.Serial(
            port=self.device_path,
            baudrate=115200,
            bytesize=8,
            parity='N',
            stopbits=1,
            timeout=5,
            write_timeout=5,
        )
        time.sleep(3)
        self._connection.reset_input_buffer()

    def write_line(self, command: str):
        if self._connection is None:
            raise Exception("Cannot write. Nano is not open")

        if not command:
            raise Exception("Emtpy command")

        if "\n" in command or "\r" in command:
            raise Exception("Command can not contain newline characters")

        payload = f"{command}\n".encode("ascii")
        bytes_written = self._connection.write(payload)

        if bytes_written != len(payload):
            raise Exception(f"Incomplete serial write to {self.device_path}: wrote {bytes_written} of {len(payload)} bytes")

        self._connection.flush()

    def read_line(self, timeout_seconds: float):
        if self._connection is None:
            raise Exception("Cannot read. Nano is not open")

        original_timeout = self._connection.timeout
        self._connection.timeout = timeout_seconds

        try:
            raw_line = self._connection.readline()
        finally:
            self._connection.timeout = original_timeout

        if not raw_line:
            return None

        if not raw_line.endswith(b"\n"):
            raise Exception(f"Incomplete serial read from {self.device_path}")

        return raw_line.decode("ascii").rstrip("\r\n")

    def send_command(self, command):
        self.write_line(command)
        first_line = self.read_line(timeout_seconds=5)

        if first_line is None:
            raise Exception(f"Nano did not receive a response in time to command {command}")

        response_lines = [first_line]

        while True:
            line = self.read_line(timeout_seconds=0.5)

            if line is None:
                break

            response_lines.append(line)

        return response_lines

    def identify(self):
        response_lines = self.send_command("identify")

        for line in response_lines:
            if line == "ID ERROR NO_SENSOR":
                raise Exception(f"Nano at {self.device_path} has no sensor ID")

            if line.startswith("ID "):
                return line[3:].strip()

        raise Exception(f"Nano at {self.device_path} did not report a sensor ID")

    def start_blinking(self):
        response_lines = self.send_command("blink_start")

        if "BLINK STARTED" not in response_lines:
            raise Exception(f"Nano at {self.device_path} did not start blinking")

    def stop_blinking(self):
        response_lines = self.send_command("blink_stop")

        if "BLINK STOPPED" not in response_lines:
            raise Exception(f"Nano at {self.device_path} did not stop blinking")

    def close(self) -> None:
        if self._connection is None:
            return

        self._connection.close()
        self._connection = None