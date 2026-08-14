//
// Created by Shuaike.Liu on 27.07.2026.
//

#include "config.h"
#include <fstream>

std::string trim(const std::string& text)
{
    const std::size_t first =
      text.find_first_not_of(" \t\r\n");

    if (first == std::string::npos)
    {
        return "";
    }

    const std::size_t last =
      text.find_last_not_of(" \t\r\n");

    return text.substr(first, last - first + 1);
}

bool loadControllerConfig(const std::string& configPath, ControllerConfig& config, std::string& errorMessage) {
    config = ControllerConfig{};
    errorMessage.clear();

    std::ifstream input(configPath);

    if (!input.is_open())
    {
        errorMessage = "Could not open config file: "
          + configPath;
        return false;
    }

    std::string currentSection;
    DeviceConfig currentDevice;
    bool hasCurrentDevice = false;
    std::string line;
    std::size_t lineNumber = 0;

    while (std::getline(input, line))
    {
        ++lineNumber;

        const std::string cleanedLine = trim(line);

        if (cleanedLine.empty() || cleanedLine.front() == '#')
        {
            continue;
        }

        if (cleanedLine.front() == '[' && cleanedLine.back() == ']')
        {
            if (hasCurrentDevice)
            {
                config.devices.push_back(currentDevice);
                currentDevice = DeviceConfig{};
                hasCurrentDevice = false;
            }

            currentSection = trim(
                cleanedLine.substr(1, cleanedLine.size() - 2)
            );

            const bool isDeviceSection =
                currentSection.size() > 7
                && currentSection.substr(0, 7) == "device:";

            if (isDeviceSection)
            {
                hasCurrentDevice = true;
            }

            continue;
        }

        const std::size_t equalsPosition = cleanedLine.find('=');

        if (equalsPosition == std::string::npos)
        {
            errorMessage = "Missing '=' in config line "
              + std::to_string(lineNumber);
            return false;
        }

        const std::string key = trim(cleanedLine.substr(0, equalsPosition));

        const std::string value = trim(cleanedLine.substr(equalsPosition + 1));

        if (key.empty() || value.empty())
        {
            errorMessage =
                "Empty key or value on config line "
                + std::to_string(lineNumber);
            return false;
        }

        if (currentSection == "controller")
        {
            if (key == "local_tower")
            {
                config.localTowerId = value;
            }
            else
            {
                errorMessage =
                    "Unknown controller property on config line "
                    + std::to_string(lineNumber)
                    + ": " + key;
                return false;
            }

            continue;
        }

        if (hasCurrentDevice)
        {
            if (key == "tower_id")
            {
                currentDevice.towerId = value;
            }
            else if (key == "pc_id")
            {
                currentDevice.pcId = value;
            }
            else if (key == "sensor_id")
            {
                currentDevice.sensorId = value;
            }
            else if (key == "expected_path")
            {
                currentDevice.expectedPath = value;
            }
            else
            {
                errorMessage =
                    "Unknown device on config line "
                    + std::to_string(lineNumber)
                    + ": " + key;
                return false;
            }

            continue;
        }

        errorMessage = "Section outside known section on config line " + std::to_string(lineNumber);

        return false;
    }

    if (hasCurrentDevice)
    {
        config.devices.push_back(currentDevice);
    }

    if (config.localTowerId.empty())
    {
        errorMessage =
            "Missing local_tower in [controller]";
        return false;
    }

    if (config.devices.empty())
    {
        errorMessage = "No devices found in config file: " + configPath;
        return false;
    }

    return true;
}
