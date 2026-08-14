//
// Created by Shuaike.Liu on 27.07.2026.
//

#ifndef LAB_WATCHDOG_CONFIG_H
#define LAB_WATCHDOG_CONFIG_H

// This module will load the PC-ID-to-Nano mapping from config/devices.ini.
// It deliberately contains no mapping yet: device identity must be verified
// before relay-control commands are enabled.

#include <string>
#include <vector>

struct DeviceConfig
{
    std::string towerId;
    std::string pcId;
    std::string sensorId;
    std::string expectedPath;
};

struct ControllerConfig
{
    std::string localTowerId;
    std::vector<DeviceConfig> devices;
};

bool loadControllerConfig(
    const std::string& configPath,
    ControllerConfig& config,
    std::string& errorMessage
);

#endif //LAB_WATCHDOG_CONFIG_H
