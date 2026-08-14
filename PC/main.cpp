// Local Linux-PC test controller for the Nano watchdog boards.
// Hardware communication will be added in serial_nano.cpp.
// ip: shu@10.153.3.39

#include <iostream>
#include <string>
#include <filesystem>
#include <chrono>
#include <thread>
#include <vector>
#include <cctype>

#include "serial_nano.h"
#include "config.h"

bool isValidSensorId(const std::string& sensorId)
{
  if (sensorId.size() != 16) {
    return false;
  }

  for (const char character : sensorId) {
    if (!std::isxdigit(
          static_cast<unsigned char>(character)))
    {
      return false;
    }
  }

  return true;
}


int main(int argc, char* argv[])
{
  if (argc != 2) {
    std::cerr << "Usage: " << argv[0] << " <config-file>" << std::endl;
    return 2;
  }

  const std::string configPath = argv[1];

  ControllerConfig config;
  std::string errorMessage;

  if (!loadControllerConfig(configPath, config, errorMessage)) {
    std::cerr << "Configuration error: "
              << errorMessage << std::endl;
    return 3;
  }

  std::cout << "Local controller tower: "
          << config.localTowerId
          << std::endl;

  for (const DeviceConfig& device : config.devices) {
    const std::string fullPcId = device.towerId + "." + device.pcId;
    std::cout << "Configured "
              << fullPcId
              << " -> "
              << device.expectedPath
              << std::endl;
  }

  bool allDevicesSucceeded = true;

  for (const DeviceConfig& device : config.devices) {

    if (device.towerId != config.localTowerId)
    {
      continue;
    }

    const std::string fullPcId = device.towerId + "." + device.pcId;

    std::cout << "\nTesting "
              << fullPcId
              << " at "
              << device.expectedPath
              << std::endl;

    if (!std::filesystem::exists(device.expectedPath))
    {
      std::cerr << "[" << fullPcId
                << "] Device configured in the .ini file does not exist"
                << std::endl;

      allDevicesSucceeded = false;
      continue;
    }

    SerialNano nano(device.expectedPath);

    if (!nano.open(errorMessage))
    {
      std::cerr << "[" << fullPcId
                << "] Can't open device: "
                << errorMessage << std::endl;

      allDevicesSucceeded = false;
      continue;
    }

    std::this_thread::sleep_for(
      std::chrono::seconds(3)
    );

    std::vector<std::string> responseLines;

    if (!nano.sendCommand(
          "identify",
          responseLines,
          errorMessage))
    {
      std::cerr << "[" << fullPcId
                << "] Command failed: "
                << errorMessage << std::endl;

      allDevicesSucceeded = false;
      continue;
    }

    for (const std::string& line : responseLines)
    {
      std::cout << "[" << fullPcId
                << "] Nano: "
                << line << std::endl;
    }
  }

  return allDevicesSucceeded ? 0 : 7;

}
