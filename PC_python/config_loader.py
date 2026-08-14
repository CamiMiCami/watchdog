from configparser import ConfigParser
from pathlib import Path

from models import ControllerConfig, DeviceConfig

def load_controller_config(config_path: str) -> ControllerConfig:
    path = Path(config_path)

    if not path.is_file():
        raise FileNotFoundError(f".ini file does not exist: {path}")

    parser = ConfigParser(interpolation=None)
    parser.read(path, encoding="utf-8")

    local_tower_id = parser["controller"].get("local_tower", "").strip()

    devices: dict[str, DeviceConfig] = {}

    for section_name in parser.sections():
        if section_name == "controller":
            continue

        parts = section_name.split(".")

        if len(parts) != 2 or not parts[0].isdigit() or not parts[1].isdigit():
            raise ValueError(
                f"Invalid device section [{section_name}]; "
                "expected format [tower.pc], for example [1.8]"
            )

        tower_id, pc_id = parts
        section = parser[section_name]

        sensor_id = section.get("sensor_id", "").strip()
        expected_path = section.get("expected_path", "").strip()

        if not sensor_id:
            raise ValueError(f"Missing Sensor ID at [{section_name}]")

        if not expected_path:
            raise ValueError(f"Missing Device Path at [{section_name}]")

        device = DeviceConfig(
            tower_id=tower_id,
            pc_id=pc_id,
            sensor_id=sensor_id,
            expected_path=expected_path,
        )

        devices[device.full_pc_id] = device

    if not devices:
        raise ValueError("Configuration contains no device sections")

    return ControllerConfig(
        local_tower_id=local_tower_id,
        devices=devices,
    )