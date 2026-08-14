from discovery import find_nano_ports
from serial_nano import SerialNano


def discover_current_paths(mappings_by_sensor_id):
    connected_ports = find_nano_ports()

    current_paths_by_pc = {}
    discovery_errors = []
    ambiguous_pc_addresses = set()

    if not connected_ports:
        discovery_errors.append("No connected Nanos found")

    print(f"Found {len(connected_ports)} connected Nanos")

    for current_path in connected_ports:
        nano = SerialNano(current_path)

        try:
            print(f"Identifying Nano at {current_path}")

            nano.open()
            sensor_id = nano.identify()
            mapping = mappings_by_sensor_id.get(sensor_id)

            if mapping is None:
                discovery_errors.append(f"Unknown Nano {sensor_id} at {current_path}")
                continue

            pc_address = mapping["pc_address"]

            if pc_address in ambiguous_pc_addresses:
                discovery_errors.append(
                    f"Additional duplicate live mapping for PC {pc_address}"
                )
                continue

            if pc_address in current_paths_by_pc:
                first_path = current_paths_by_pc.pop(pc_address)
                ambiguous_pc_addresses.add(pc_address)

                discovery_errors.append(
                    f"Duplicate live mapping for PC {pc_address}: "
                    f"{first_path} and {current_path}; PC disabled"
                )
                continue

            current_paths_by_pc[pc_address] = current_path
            print(f"Mapped PC {pc_address} to {current_path}")

        except Exception as error:
            discovery_errors.append(
                f"Could not identify {current_path}: {error}"
            )

        finally:
            nano.close()

    for mapping in mappings_by_sensor_id.values():
        pc_address = mapping["pc_address"]

        if (pc_address not in current_paths_by_pc and pc_address not in ambiguous_pc_addresses):
            discovery_errors.append(f"Commissioned PC {pc_address} has no connected Nano")

    return current_paths_by_pc, discovery_errors
