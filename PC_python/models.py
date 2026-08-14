from dataclasses import dataclass

@dataclass
class DeviceConfig:
    tower_id: str
    pc_id: str
    sensor_id: str
    expected_path: str

    @property
    def full_pc_id(self):
        return f"{self.tower_id}.{self.pc_id}"

@dataclass
class ControllerConfig:
    local_tower_id: str
    devices: dict[str, DeviceConfig]