import unittest
from unittest.mock import patch

from ..runtime_mapping import discover_current_paths


class FakeSerialNano:
    sensor_ids_by_path = {}

    def __init__(self, device_path):
        self.device_path = device_path

    def open(self):
        pass

    def identify(self):
        return self.sensor_ids_by_path[self.device_path]

    def close(self):
        pass


class RuntimeMappingTests(unittest.TestCase):
    def test_sensor_identity_wins_when_ports_are_swapped(self):
        mappings_by_sensor_id = {
            "SENSOR_A": {
                "sensor_id": "SENSOR_A",
                "pc_address": "1.1",
            },
            "SENSOR_B": {
                "sensor_id": "SENSOR_B",
                "pc_address": "1.2",
            },
        }

        FakeSerialNano.sensor_ids_by_path = {
            "/dev/ttyUSB0": "SENSOR_B",
            "/dev/ttyUSB1": "SENSOR_A",
        }

        with patch(
            "runtime_mapping.find_nano_ports",
            return_value=[
                "/dev/ttyUSB0",
                "/dev/ttyUSB1",
            ],
        ), patch(
            "runtime_mapping.SerialNano",
            FakeSerialNano,
        ):
            result = discover_current_paths(
                mappings_by_sensor_id
            )

        self.assertEqual(
            result,
            {
                "1.1": "/dev/ttyUSB1",
                "1.2": "/dev/ttyUSB0",
            },
        )
