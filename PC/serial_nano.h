//
// Created by Shuaike.Liu on 27.07.2026.
//

#ifndef LAB_WATCHDOG_SERIAL_NANO_H
#define LAB_WATCHDOG_SERIAL_NANO_H

// This module will own the USB-serial connection to exactly one Nano.
// Keep Linux/termios details here rather than spreading them through main.cpp.

#include <string>
#include <vector>

#include <termios.h>


enum class ReadResult
{
    LineReceived,
    Timeout,
    Error
};


class SerialNano
{
public:
    SerialNano(std::string devicePath);

    std::string devicePath() const;

    ~SerialNano();

    bool open(std::string& errorMessage);

    bool isOpen() const;

    void close();

    bool writeLine(const std::string& line, std::string& errorMessage);

    ReadResult readLine(std::string& line, int timeoutMilliseconds, std::string& errorMessage);

    bool sendCommand(const std::string& command, std::vector<std::string>& responseLines,
        std::string& errorMessage);

private:
    std::string devicePath_;
    int fileDescriptor_ = -1;
    termios originalSettings_{};
    bool hasOriginalSettings_ = false;

    std::string receiveBuffer_;

    bool configurePort(std::string& errorMessage);
};

#endif //LAB_WATCHDOG_SERIAL_NANO_H
