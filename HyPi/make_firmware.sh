#!/bin/bash

#set -euo pipefail

export LC_ALL=C

fqbn='arduino:avr:nano:cpu=atmega328old'
sketch='./On_Off_Test'
libs=('DallasTemperature'
      'OneWire')
device="${1:?expected device path (e.g. /dev/ttyUSB0)}"

check_libraries() {
    installed=$(arduino-cli lib list)
    missing=()
    for lib in "${libs[@]}"; do
        if ! grep -q "^${lib}" <<< "$installed"; then
            missing+=("${lib}")
        fi
    done
    if (( "${#missing[@]}" > 0 )); then
        printf '%s\n' "${missing[@]}"
    fi
}

main() {
    echo "Checking for missing libraries..."
    readarray -t missing <<< "$(check_libraries)"
    if [[ "${missing[*]}" != '' ]]; then
        echo "The following libraries are missing: ${missing[*]}"
        echo -n "Install them? (y/N) "
        read -r answer
        if [[ "$answer" == 'y' || "$answer" == 'Y' ]]; then
            arduino-cli lib install "${missing[@]}"
        fi
    fi
    echo "Compiling..."
    arduino-cli compile --fqbn "$fqbn" "$sketch"
    echo "Uploading..."
    arduino-cli upload -p "$device" --fqbn "$fqbn" "$sketch"
}

main "$@"
