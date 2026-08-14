//
// Created by Shuaike.Liu on 27.07.2026.
// ip: shu@10.153.3.39
//
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>

#include "serial_nano.h"

#include <iostream>

SerialNano::SerialNano(std::string devicePath)
  : devicePath_(devicePath)
{
}

std::string SerialNano::devicePath() const
{
  return devicePath_;
}

bool SerialNano::isOpen() const
{
  if (fileDescriptor_ != -1) {
    return true;
  }
  return false;
}

bool SerialNano::configurePort(std::string &errorMessage)
{
  if (tcgetattr(fileDescriptor_, &originalSettings_) == -1) {
    errorMessage = "Read serial settings failed: " + std::string(std::strerror(errno));
    return false;
  }

  hasOriginalSettings_ = true;

  termios settings = originalSettings_;

  cfmakeraw(&settings);

  if (cfsetispeed(&settings, B115200) == -1 || cfsetospeed(&settings, B115200) == -1) {
    errorMessage = "Could not set serial port baud rate " + std::string(std::strerror(errno));
    return false;
  }

  std::cout << "Original flag: " << originalSettings_.c_cflag << std::endl; // For debug only

  settings.c_cflag = settings.c_cflag | CLOCAL;
  settings.c_cflag = settings.c_cflag | CREAD;
  settings.c_cflag = settings.c_cflag & ~CSTOPB;
  settings.c_cflag = settings.c_cflag & ~PARENB;
  settings.c_cflag = settings.c_cflag & ~CRTSCTS;
  settings.c_cflag = settings.c_cflag & ~CSIZE;
  settings.c_cflag = settings.c_cflag | CS8;

  settings.c_cc[VMIN] = 0;
  settings.c_cc[VTIME] = 0;

  if (tcsetattr(fileDescriptor_, TCSANOW, &settings) == -1)
  {
    errorMessage = "Could not apply serial settings: "
      + std::string(std::strerror(errno));
    return false;
  }

  if (tcflush(fileDescriptor_, TCIFLUSH) == -1)
  {
    errorMessage = "Could not clear old serial input: "
      + std::string(std::strerror(errno));
    return false;
  }

  std::cout << "Set flag: " <<settings.c_cflag << std::endl; // For debug only

  return true;
}

bool SerialNano::open(std::string& errorMessage)
{
  if (isOpen()){
    return true;
  }

  fileDescriptor_ = ::open(
    devicePath_.c_str(),
    O_RDWR | O_NOCTTY | O_NONBLOCK
  );

  if (fileDescriptor_ == -1){
    errorMessage = "Could not open" + devicePath_ + ":" + std::strerror(errno);
    return false;
  }

  if (!configurePort(errorMessage)){
    close();
    return false;
  }

  return true;
}

void SerialNano::close()
{
  if (!isOpen()) {
    return;
  }

  if (hasOriginalSettings_)
  {
    tcsetattr(fileDescriptor_, TCSANOW, &originalSettings_);
    hasOriginalSettings_ = false;
  }

  ::close(fileDescriptor_);
  fileDescriptor_ = -1;
}

bool SerialNano::writeLine(const std::string& line, std::string& errorMessage)
{
  errorMessage.clear();

  if (!isOpen()) {
    errorMessage = "Cannot write: serial device is not open.";
    return false;
  }

  if (line.empty()) {
    errorMessage = "Command cannot be empty.";
    return false;
  }

  if (line.find('\n') != std::string::npos
    || line.find('\r') != std::string::npos)
  {
    errorMessage = "Command must not contain newlines.";
    return false;
  }

  const std::string message = line + '\n';

  std::size_t totalWritten = 0;

  while (totalWritten < message.size()) {
    const ssize_t result = ::write(fileDescriptor_,
      message.data() + totalWritten,
      message.size() - totalWritten);

    if (result > 0) {
      totalWritten += static_cast<std::size_t>(result);
      continue;
    }

    if (result == -1 && errno == EINTR) {
      continue;
    }

    if (result == -1) {
      errorMessage = "Could not write to device " + devicePath_ + ":" + std::strerror(errno);
      return false;
    }

    errorMessage = "Serial write did not write anything";
    return false;
  }

  if (tcdrain(fileDescriptor_) == -1) {
    errorMessage = "Could not finish transmission: " + std::string(std::strerror(errno));
    return false;
  }

  return true;
}

ReadResult SerialNano::readLine(std::string& line, int timeoutMilliseconds, std::string& errorMessage)
{
  line.clear();
  errorMessage.clear();

  if (!isOpen()) {
    errorMessage = "Read failed: serial device is not open.";
    return ReadResult::Error;
  }

  while (true)
  {
    const std::size_t newlinePosition =
      receiveBuffer_.find('\n');

    if (newlinePosition != std::string::npos) {
      line = receiveBuffer_.substr(0, newlinePosition);

      receiveBuffer_.erase(0, newlinePosition + 1);

      if (!line.empty() && line.back() == '\r')
      {
        line.pop_back();
      }

      return ReadResult::LineReceived;
    }

    pollfd descriptor{};
    descriptor.fd = fileDescriptor_;
    descriptor.events = POLLIN;

    int pollResult;

    do {
      pollResult = ::poll(&descriptor, 1, timeoutMilliseconds);
    } while (pollResult == -1 && errno == EINTR);

    if (pollResult == 0) {
      errorMessage = "Timed out while waiting for response from " + devicePath_;
      return ReadResult::Timeout;
    }

    if (pollResult == -1) {
      const int errorNumber = errno;
      errorMessage = "Could not get serial data: " + std::string(std::strerror(errorNumber));
      return ReadResult::Error;
    }

    if (descriptor.revents & (POLLERR | POLLNVAL)) {
      errorMessage = "Serial device reported a error.";
      return ReadResult::Error;
    }

    char buffer[256];

    const ssize_t bytesRead = ::read(fileDescriptor_, buffer, sizeof(buffer));

    if (bytesRead > 0){
      receiveBuffer_.append(buffer, static_cast<std::size_t>(bytesRead));
      continue;
    }

    if (bytesRead == -1
    && (errno == EAGAIN || errno == EWOULDBLOCK))
    {
      continue;
    }

    if (bytesRead == -1)
    {
      const int errorNumber = errno;
      errorMessage = "Could not read from " + devicePath_
        + ": " + std::strerror(errorNumber);
      return ReadResult::Error;
    }

    errorMessage = "Serial device closed while reading.";
    return ReadResult::Error;
  }
}

bool SerialNano::sendCommand(const std::string& command, std::vector<std::string>& responseLines,
        std::string& errorMessage) {
  responseLines.clear();
  errorMessage.clear();

  if (!writeLine(command, errorMessage)) {
    return false;
  }

  std::string line;

  ReadResult result = readLine(line, 5000, errorMessage);

  if (result != ReadResult::LineReceived) {
    if (result == ReadResult::Timeout) {
      errorMessage = "Nano did not respond in time to command: "
        + command;
    }
    return false;
  }

  responseLines.push_back(line);

  while (true)
  {
    result = readLine(line, 300, errorMessage);

    if (result == ReadResult::LineReceived)
    {
      responseLines.push_back(line);
      continue;
    }

    if (result == ReadResult::Timeout)
    {
      errorMessage.clear();
      return true;
    }

    return false;
  }
}

SerialNano::~SerialNano()
{
  close();
}

