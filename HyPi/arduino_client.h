#ifndef ARDUINO_CLIENT_H_
#define ARDUINO_CLIENT_H_

#include <string>

#define PORT 4000
#define ARDUINOS 8

void arduino_start( int arduino_nr, int port);

bool arduino_spread( int port, const std::string command, bool block = false);

bool read_socket( int socket_fd, std::string &command);

int connect_server( int port);

extern int rack;

#endif // ARDUINO_CLIENT_H_
