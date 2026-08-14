from mapping_store import load_mapping_database
from runtime_mapping import discover_current_paths
from serial_nano import SerialNano
from nano_initial import nano_init

import requests

class SetupError(Exception):
    pass

def send_command_to_pc(current_paths_by_pc, mappings_by_pc_address, pc_address, command):
    current_path = current_paths_by_pc.get(pc_address)

    if current_path is None:
        raise SetupError(f"PC {pc_address} has no Nano connected")

    mapping = mappings_by_pc_address.get(pc_address)

    if mapping is None:
        raise Exception( f"PC {pc_address} is not setup")

    expected_sensor_id = mapping["sensor_id"]

    nano = SerialNano(current_path)

    try:
        try:
            nano.open()
            reported_sensor_id = nano.identify()

        except Exception as error:
            raise SetupError(
                f"Could not verify PC {pc_address} at "
                f"{current_path}: {error}"
            ) from error

        if reported_sensor_id != expected_sensor_id:
            raise SetupError(
                f"Identity mismatch for PC {pc_address}: "
                f"expected {expected_sensor_id}, "
                f"reported {reported_sensor_id}"
            )

        print(f"PC {pc_address} with Nano sensor {reported_sensor_id}")

        return nano.send_command(command)

    finally:
        nano.close()

def main():

    initialization_result = nano_init()

    if initialization_result != 0:
        print("Nano initialization failed")
        return initialization_result

    print("Nano initialization completed")

    database_path = "config/mappings.json"

    try:
        database = load_mapping_database(database_path)
    except Exception:
        print("Could not load mapping database")
        return 1

    controller_id = database["controller_id"]
    print(f"Controller ID: {controller_id}")

    mappings_by_sensor_id = {}
    mappings_by_pc_address = {}

    for mapping in database["mappings"]:
        sensor_id = mapping["sensor_id"]
        pc_address = mapping["pc_address"]

        mappings_by_sensor_id[sensor_id] = mapping
        mappings_by_pc_address[pc_address] = mapping

    print(f"Loaded {len(mappings_by_sensor_id)} nano mappings")

    for sensor_id, mapping in mappings_by_sensor_id.items():
        print( f"{sensor_id} -> {mapping['pc_address']}")

    try:
        current_paths_by_pc, discovery_errors = discover_current_paths(mappings_by_sensor_id)
    except Exception as error:
        print(f"Runtime discovery failed: {error}")
        return 1

    if discovery_errors:
        print("\nDiscovery warnings:")

        for error in discovery_errors:
            print(f"  WARNING: {error}")

    print("\n Current runtime mapping: ")
    for pc_address, current_path in current_paths_by_pc.items():
        print(f"  {pc_address} -> {current_path}")

    target_pc_address = "1.1"
    test_command = "version"

    print(f"\nSending {test_command} to PC {target_pc_address}")

    try:
        try:
            response_lines = send_command_to_pc(
                current_paths_by_pc,
                mappings_by_pc_address,
                target_pc_address,
                test_command,
            )

        except SetupError as error:
            print(f"Cached target path failed: {error}")
            print("Refreshing runtime Nano paths...")

            refreshed_paths_by_pc, retry_errors = discover_current_paths(
                mappings_by_sensor_id
            )

            current_paths_by_pc = refreshed_paths_by_pc

            if retry_errors:
                print("\nRetry warnings:")

                for error in retry_errors:
                    print(f"  WARNING: {error}")

            response_lines = send_command_to_pc(
                current_paths_by_pc,
                mappings_by_pc_address,
                target_pc_address,
                test_command,
            )

    except Exception as error:
        print(f"Targeted command failed: {error}")
        return 1

    for line in response_lines:
        print(f"[{target_pc_address}] Nano: {line}")

    return 0

if __name__ == "__main__":
    raise SystemExit(main())
