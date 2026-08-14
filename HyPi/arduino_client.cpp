#include "arduino_client.h"
#include <iostream>
#include <cstring>
#include <string>
#include <sstream>

#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "arduino_watchdog.h"
#include "global.h"
#include "mongo.h"
#include "arduino_ftp.h"
#include "inih/INIReader.h"

using namespace std;

int rack;

std::string arduino_command( ArduinoWatchdog* arduino, Mongo& mongo, const std::string command, const int& port)
{
	std::string response = "{";
	if( arduino)
	{
		std::string pc = "PC_" + to_string(rack) + "_" + to_string(port - PORT);
		rapidjson::Document doc = mongo.find_one( document{} << "_id" << pc << finalize);
		time_t rawtime;
		time_t power_time;
		time_t connected_time;
		time(&rawtime);
		power_time = rawtime;
		connected_time = rawtime;

		if( arduino->connected())
		{
			std::string::size_type st;
			std::string temp_s;
			bool power = false;
			double temp = -200;

      arduino->read_clear();

      response += "\r\n\"power\": ";

			arduino->write(command);

      while( temp_s.empty())
      {
        temp_s	= arduino->readline();
        if( !temp_s.compare("-1"))
          return "";
      }
      istringstream iss(temp_s);
      std::string status_line, temp_line;
      getline( iss, status_line);
      getline( iss, temp_line);
      trim(status_line);
      trim(temp_line);
			// Read the power status from pi
			if( status_line.find("on") != std::string::npos)
				power = true;
      if( power)
        response += "true";
      else
        response += "false";
			response += ",\r\n\"temp\": ";
			// Read the temperature from pi
      try
      {
        temp = stod(temp_line, &st);
      }
      catch( std::invalid_argument e)
      {
        cout << temp_line << " FEHLER " << port << status_line << "/" << temp_s << endl << endl;
      }
			response += temp_line;
      response += "\r\n";
			if( doc.IsObject())
			{
				if( doc.HasMember("power") && doc["power"] == power && doc.HasMember("power_switched"))
					power_time = doc["power_switched"].GetInt();
				if( doc.HasMember("connected") && doc["connected"] == true && doc.HasMember("connected_switched"))
					connected_time = doc["connected_switched"].GetInt();
			}
			mongo.update_one( 
					document{} << "_id" << pc << finalize,
					document{} << 
					"$currentDate" << open_document
						<< "modified" << true
					<< close_document <<
					"$set" << open_document
						<< "rack" << rack
						<< "pc" << port - PORT
						<< "power" << power
						<< "power_switched" << static_cast<int32_t>(power_time)
						<< "temp" << temp
						<< "executed" << static_cast<int32_t>(rawtime)
						<< "connected" << true
						<< "connected_switched" << static_cast<int32_t>(connected_time)
					<< close_document
         << "$max" << open_document
          << "max_temp" << temp
         << close_document
        << "$min" << open_document
          << "min_temp" << temp
         << close_document << finalize,
					true);
		}
		else
		{
			if( doc.IsObject())
			{
				if( doc.HasMember("connected") && doc["connected"] == false && doc.HasMember("connected_switched"))
				connected_time = doc["connected_switched"].GetInt();
			}

			mongo.update_one(
					document{} << "_id" << pc << finalize,
					document{} << 
					"$currentDate" << open_document 
						<< "modified" << true
					<< close_document <<
					"$set" << open_document
						<< "rack" << rack
						<< "pc" << port - PORT
						<< "connected" << false
						<< "connected_switched" << static_cast<int32_t>(connected_time)
					<< close_document << finalize,
					true);
					
		}
	}
  response += "}";
	return response;
}

bool get_from_socket( const int& socket_fd, const int& port, ArduinoWatchdog* arduino, Mongo& mongo)
{

	struct sockaddr_in client_addr;
	socklen_t client_len;
	bool exit = false;
  bool status = false;
	client_len = sizeof(client_addr);

	int connection_fd = accept( socket_fd, reinterpret_cast<struct sockaddr*>( &client_addr), &client_len);

	if( connection_fd < 0)
	{
		cerr << "ERROR on accept on port " << port << endl;
		return false;
	}
  cout << "accepted " << port << endl;

	char buffer[256];
	memset( buffer, 0, 256);
	std::string text;
	if( read( connection_fd, buffer, 255) < 0)
	{
		cerr << "ERROR while reading from port " << port << endl;
	}
	else
	{
		text = buffer;
		// TODO (jonas): maybe read more text if input longer then 255 chars;
		trim(text);

		bool html = false;

		if( text.find("POST /") != string::npos)
		{
			html = true;
			text = text.substr(text.find("\n")+1);
			while( text.find(": ") != string::npos)
				text = text.substr(text.find("\n")+1);
      trim(text);
		}
    else if( text.compare("status") && text.compare("ping"))
    {
      close( connection_fd);
    }
    else
    {
      status = true;
    }

    cout << port << ": " << text << endl;

		if( !text.compare("quit"))
		{
			exit = true;
		}
    if( arduino)
    {
      std::string temp = "{}";
      if( !text.compare("update"))
      {
        if( arduino->connected())
        {
  				cout << arduino->upload("firmware.hex") << endl;
        }
			}
      else if( !text.compare("ping"))
      {
        temp = "{\"status\": \"alive\"}";
        status = true;
      }
      else if( !exit)
      {
        temp = arduino_command( arduino, mongo, text, port);
      }
      else
      {
        temp = "{ \"status\": \"suicide\"}";
      }
      if( html)
      {
        std::string response = "HTTP/1.1 200 OK\r\n";
        response += "Content-Type: application/json\r\n\r\n";
        response += temp;
        write( connection_fd, response.c_str(), response.length());
      }
      else if(status)
      {
        write( connection_fd, temp.c_str(), temp.length());
      }
    }
	}
	close(connection_fd);
	return exit;
}

void do_idle_task(const int& port, ArduinoWatchdog* arduino, Mongo& mongo)
{
//	cout << "IDLE (" << port << ")" << endl;
	arduino_command( arduino, mongo, "status", port);
}

void arduino_start( int arduino_nr, int port)
{
	int socket_fd;

	ArduinoWatchdog* arduino = nullptr;
	Mongo mongo("otto");
	mongo.connect("lab", "status");

  std::string port_string;
  INIReader reader("ports.ini");
  port_string = "/dev/serial/by-path/";
  port_string += reader.Get("ports", "prevfix", "");
  port_string += reader.Get("ports", to_string(arduino_nr+1), "");
  port_string += reader.Get("ports", "suffix", "");
  cout << port_string << endl;

  arduino = new ArduinoWatchdog(port_string);

	socket_fd = connect_server(port);
  if( socket_fd == -1)
    return;
	
  bool exit = false;

	cout << arduino_nr << " started on port " << port << endl;
	struct timeval tv;
	fd_set readfds;
	fd_set master;


	FD_ZERO(&master);
	FD_SET(socket_fd, &master);

	while( !exit)
	{
		if( arduino_nr >= 0)
		{
			readfds = master;
			tv.tv_sec = 10;
			tv.tv_usec = 0;
			int n = select( socket_fd + 1, &readfds, nullptr, nullptr, &tv);

			if( n == 0)
			{
				do_idle_task(port, arduino, mongo);
			}
			else if( n == -1)
			{
				cout << "ERROR " << endl;
			}
			else
			{
				exit = get_from_socket( socket_fd, port, arduino, mongo);
			}
		}
		else
			exit = get_from_socket( socket_fd, port, arduino, mongo);
	}
  if( arduino)
    delete arduino;
	close(socket_fd);
}

bool arduino_spread( int port, const std::string command, bool block)
{
	int socket_fd;

	struct sockaddr_in remote_addr;

	if( (socket_fd = socket( AF_INET, SOCK_STREAM, 0)) == -1)
	{
		cerr << "ERROR failed to obtain Socket descriptor for port: " << port << endl;
		return false;
	}

	remote_addr.sin_family = AF_INET;
	remote_addr.sin_port = htons( static_cast<uint16_t>(port));
	inet_pton( AF_INET, "127.0.0.1", &remote_addr.sin_addr);
	memset( &(remote_addr.sin_zero), 0, 8);

	if( connect( socket_fd, reinterpret_cast< struct  sockaddr*>( &remote_addr), sizeof(struct sockaddr)) == -1)
	{
		cerr << "ERROR failed to connect to the host for port " << port << endl;
    close( socket_fd);
		return false;
	}

  std::string cmd = "";

  if( block)
  {
    cmd = "HTTP POST / 1.1\r\n\r\n"; 
  }

  cmd += command;

	send( socket_fd, cmd.c_str(), cmd.length(), 0);
  if( block)
  {
    char buffer[128];
    recv( socket_fd, buffer, 128, 0);
  }

	close( socket_fd);

  return true;
}

bool read_socket( int socket_fd, std::string& command)
{

	struct sockaddr_in client_addr;
	socklen_t client_len;
	bool exit = false;
  bool status = false;
	client_len = sizeof(client_addr);

	int connection_fd = accept( socket_fd, reinterpret_cast<struct sockaddr*>( &client_addr), &client_len);

	if( connection_fd < 0)
	{
		cerr << "ERROR on accept on port " << PORT << endl;
		return false;
	}

	char buffer[256];
	memset( buffer, 0, 256);
	std::string text;
	if( read( connection_fd, buffer, 255) < 0)
	{
		cerr << "ERROR while reading from port " << PORT << endl;
	}
	else
	{
		text = buffer;
		// TODO (jonas): maybe read more text if input longer then 255 chars;
		trim(text);

		bool html = false;

		if( text.find("POST /") != std::string::npos)
		{
			html = true;
			text = text.substr(text.find("\n")+1);
			while( text.find(": ") != std::string::npos)
				text = text.substr(text.find("\n")+1);
      trim(text);
		}
    else
    {
      status = true;
    }

		if( !text.compare("quit"))
		{
			exit = true;
		}

    if( html)
    {
      std::string response = "HTTP/1.1 200 OK\r\n";
      response += "Content-Type: application/json\r\n\r\n";
      response += "{}";
      write( connection_fd, response.c_str(), response.length());
    }
    command = text;

	}
	close( connection_fd);
	return exit;
}

int connect_server( int port)
{
  int socket_fd;
  struct sockaddr_in server_addr;

	int flags = SOCK_STREAM;
  socket_fd = socket( AF_INET, flags, 0);
  if( socket_fd < 0)
  {
    cerr << "ERROR opening socket for port " << port << endl;
    return 1;
  }

  memset( reinterpret_cast< char*>(&server_addr), 0, sizeof( server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_addr.s_addr = INADDR_ANY;
  server_addr.sin_port = htons( static_cast<uint16_t>( port));
  bool binded = false;
  int bind_try = 0;

  do {
    if( bind_try)
      sleep(1);
    binded = (bind( socket_fd, reinterpret_cast<struct sockaddr*>(&server_addr), sizeof(server_addr)) < 0);
    bind_try++;
    cout << port << ": bind try " << bind_try << endl;
  }while( !binded && bind_try < 10);
  if( !binded)
  {
    cerr << "ERROR on binding on port " << port << endl;
    close( socket_fd);
    return -1;
  }

  listen( socket_fd, 5);
  return socket_fd;
}

