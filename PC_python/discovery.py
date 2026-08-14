import os
from serial.tools import list_ports

def find_nano_ports():
    nano_ports = []

    for port in list_ports.comports():
        if port.vid == 0x1A86 and port.pid == 0x7523:
            nano_ports.append(find_by_path(port.device))

    return sorted(nano_ports)

def find_by_path(device_path):
    by_path_directory = "/dev/serial/by-path"

    if not os.path.isdir(by_path_directory):
        return device_path

    real_device_path = os.path.realpath(device_path)
    matching_paths = []

    for name in os.listdir(by_path_directory):
        candidate_path = os.path.join(by_path_directory, name)

        if os.path.realpath(candidate_path) == real_device_path:
            matching_paths.append(candidate_path)

    if not matching_paths:
        return device_path

    preferred_paths = [
        path
        for path in matching_paths
        if "-usb-" in os.path.basename(path)
    ]

    return sorted(preferred_paths or matching_paths)[0]
