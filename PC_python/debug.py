from mapping_store import load_mapping_database
from runtime_mapping import discover_current_paths
from serial_nano import SerialNano

database_path = "config/mappings.json"

database = load_mapping_database(database_path)

mappings_by_sensor_id = {}
for mapping in database["mappings"]:
    sensor_id = mapping["sensor_id"]
    mappings_by_sensor_id[sensor_id] = mapping

print(mappings_by_sensor_id)

for sensor_id, mapping in mappings_by_sensor_id.items():
    print(f"{sensor_id} -> {mapping['pc_address']} ")