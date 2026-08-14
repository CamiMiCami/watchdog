from discovery import find_nano_ports
from mapping_store import load_mapping_database, save_mapping_database
from serial_nano import SerialNano


def nano_init():
    database_path = "config/mappings.json"

    try:
        database = load_mapping_database(database_path)
    except Exception as error:
        print(f"Could not load mapping database: {error}")
        return 1

    known_sensor_ids = {
        mapping["sensor_id"]
        for mapping in database["mappings"]
    }

    used_pc_addresses = {
        mapping["pc_address"]
        for mapping in database["mappings"]
    }

    connected_ports = find_nano_ports()

    if not connected_ports:
        print("No serial ports corresponding to Nano discovered")
        return 1

    print(f"Discovered {len(connected_ports)} Nano ports")

    discovered_nanos = []
    identification_failed = False

    for current_path in connected_ports:
        nano = SerialNano(current_path)

        try:
            print(f"Identifying Nano at {current_path}")

            nano.open()
            sensor_id = nano.identify()

            discovered_nanos.append(
                {
                    "sensor_id": sensor_id,
                    "current_path": current_path,
                }
            )

        except Exception as error:
            print(f"Failed to identify {current_path}: {error}")
            identification_failed = True

        finally:
            nano.close()

    unknown_nanos = []

    for nano_info in discovered_nanos:
        sensor_id = nano_info["sensor_id"]
        current_path = nano_info["current_path"]

        if sensor_id in known_sensor_ids:
            print(f"KNOWN: {sensor_id} at {current_path}")
        else:
            print(f"UNKNOWN: {sensor_id} at {current_path}")
            unknown_nanos.append(nano_info)

    print(f"{len(unknown_nanos)} unknown Nano(s) require setup")

    if identification_failed:
        print("Setup stopped because not every connected Nano could be identified")
        return 1

    for nano_info in unknown_nanos:
        sensor_id = nano_info["sensor_id"]
        current_path = nano_info["current_path"]

        print(f"\nPreparing unknown Nano {sensor_id} at {current_path}")

        input("Press Enter to blink this Nano...")

        nano = SerialNano(current_path)
        blinking_started = False

        try:
            nano.open()
            nano.start_blinking()
            blinking_started = True

            while True:
                pc_address = input("Enter the ip of the PC of the blinking Nano: ").strip()

                if not pc_address:
                    print("PC address cannot be empty")
                    continue

                if pc_address in used_pc_addresses:
                    print(
                        f"PC address {pc_address} "
                        "is already assigned"
                    )
                    continue

                # needs more

                break

            nano.stop_blinking()
            blinking_started = False

        except Exception as error:
            print(
                f"Could not setup Nano "
                f"{sensor_id}: {error}"
            )
            return 1

        finally:
            if blinking_started:
                try:
                    nano.stop_blinking()
                except Exception as error:
                    print(f"Could not stop blinking: {error}")

            nano.close()

        new_mapping = {
            "sensor_id": sensor_id,
            "pc_address": pc_address,
            "path_at_setup": current_path,
        }

        database["mappings"].append(new_mapping)

        try:
            save_mapping_database(
                database_path,
                database,
            )
        except Exception as error:
            database["mappings"].pop()
            print(f"Could not save mapping: {error}")
            return 1

        known_sensor_ids.add(sensor_id)
        used_pc_addresses.add(pc_address)

        print(f"Saved mapping: {sensor_id} -> {pc_address}")

    print("\nSetup completed")

    return 0

if __name__ == "__main__":
    raise SystemExit(nano_init())
