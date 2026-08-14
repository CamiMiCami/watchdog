import json
import os

def load_mapping_database(file_path):
    if not os.path.isfile(file_path):
        raise FileNotFoundError(
            f"Mapping database does not exist: {file_path}"
        )

    with open(file_path, "r", encoding="utf-8") as file:
        database = json.load(file)

    return database

def save_mapping_database(file_path, database):
    temporary_path = f"{file_path}.tmp"

    with open(temporary_path, "w", encoding="utf-8") as file:
        json.dump(database, file, indent=2)
        file.write("\n")

    os.replace(temporary_path, file_path)