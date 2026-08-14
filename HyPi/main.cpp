#include <iostream>
#include <thread>
#include <string>
#include <cstring>
#include <unistd.h>
#include <chrono>
#include <thread>
#include <sys/stat.h>

#include "arduino_client.h"
#include "arduino_watchdog.h"
#include "arduino_ftp.h"
#include "global.h"


using namespace std;
using namespace chrono;

void revive_thread( thread* threads[], int index)
{

  if( index > 0 && index <= ARDUINOS)
  {
    cout << "try to connect" << endl;
    if( arduino_spread( PORT + index, "quit"))
    {
      cout << "next wait for it" << endl;
      threads[index-1]->join();
    }
    else
    {
      cout << "detach it to get rid of it" << endl;
      threads[index-1]->detach();
    }
    cout << "delete" << endl;
    delete threads[index-1];
    cout << "create new " << endl;
    threads[index-1] = new thread( arduino_start, index-1, PORT + index);
  }
}

int main(int argc, char** argv)
{
  char buffer[128];
  bool upgrade = false;
  gethostname( buffer, 128);
  std::string host_name = buffer;
  if( host_name.find("hyPi") != std::string::npos)
  {
    ftp_init();	
    thread* threads[ARDUINOS];

    host_name = host_name.substr(4);
    rack = static_cast<int>(stol(host_name));
    init_avrdude();
  	atexit(release_avrdude);


    
    int socket_fd = connect_server(PORT);
    bool exit = false;
    if( socket_fd == -1)
    {
      return 2;
    }

    cout << "hyPi Server started " << host_name <<  endl;
    struct timeval tv;
    fd_set readfds;
    fd_set master;


    FD_ZERO(&master);
    FD_SET(socket_fd, &master);

    // start threads
    for( int i = 0; i < ARDUINOS; ++i)
  	{
  		threads[i] = new thread(arduino_start, i, PORT + i + 1);
      this_thread::sleep_for(seconds(2));
  	}

    std::string command;

    while( !exit)
    {

      if( !command.empty())
      {
        size_t pos;
        trim(command);
        cout << command << endl;
        
        if( (pos = command.find("update")) != std::string::npos)
        {
          if( download_firmware())
          {
            for( int i = 0; i < ARDUINOS; ++i)
            {
              arduino_spread( PORT + 1 +i, "update", true);
            }
          }
        }
        else if( (pos = command.find("upgrade")) != std::string::npos)
        {
          upgrade = true;
          exit = true;
          break;
        }
        else if( (pos = command.find("status")) != std::string::npos)
        {
          for( int i = 0; i < ARDUINOS; ++i)
          {
            if( !arduino_spread( PORT + i + 1, "ping", false))
            {
              cout << "revive port " << i+1 << endl;
              revive_thread( threads, i+1);
            }
          }
        }
        else if( (pos = command.find("revive")) != std::string::npos)
        {
          int thread_number;
          try{
            thread_number = static_cast<int>( stol(command.substr( pos + strlen("revive "))));
            revive_thread( threads, thread_number);
          }
          catch( invalid_argument e)
          {
            cerr << "no or wrong number send " << command.substr(pos + strlen("revive ")) << endl;
          }
        }
        command = "";
      }

      readfds = master;
      tv.tv_sec = 10;
      tv.tv_usec = 0;
      int n = select( socket_fd + 1, &readfds, nullptr, nullptr, &tv);

      // idle stuff
      if( n == 0)
      {
        /*for( int i = 0; i < ARDUINOS; ++i)
        {
          if( !arduino_spread( PORT + i + 1, "ping", false))
          {
            cout << "revive port " << i+1 << endl;
            revive_thread( threads, i+1);
          }
        }*/
      }
      else if( n == -1)
      {
        cout << "ERROR " << endl;
      }
      else
      {
        exit = read_socket( socket_fd, command);
      }
    }
    close(socket_fd);
    
    // kill all threads
    for( int i = 0; i < ARDUINOS; ++i)
    {
      if( arduino_spread( PORT + i + 1, "quit"))
        threads[i]->join();
      else
        threads[i]->detach();
      delete threads[i];
    }
  }

  if( upgrade)
  {
    unlink(argv[0]);
    download_core();
    chmod( argv[0], S_IXUSR | S_IXGRP | S_IXOTH);
  }

  return 0;
}

