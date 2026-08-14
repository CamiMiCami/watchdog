#include "arduino_ftp.h"

#include <cstring>
#include <string>
#include <vector>
//#include <sstream>
#include <fstream>
#include <ftplib.h>
#include <iostream>

using namespace std;

void ftp_init()
{
  FtpInit();
}

bool download_firmware()
{
  
  netbuf* ftp;
  bool return_code = true;

  if( !FtpConnect( FTP_SERVER, &ftp))
  {
    return false;
  }

  if( FtpLogin( FTP_USER, "", ftp))
  {
    if( FtpChdir( "pc_observer/firmware", ftp))
    {
      if( FtpNlst( "fw.txt", "", ftp))
      {
        ifstream fw("fw.txt");
        string line;
        vector<string> firmware;
        while( getline( fw, line, '\n'))
          if( !line.empty())
            firmware.push_back( line);

        if( !firmware.empty())
        {
          cout << "download firmware " << firmware.back() << endl;
          if( !FtpGet( "firmware.hex", firmware.back().c_str(), FTPLIB_IMAGE, ftp))
          {
            return_code = false;
          }
        }
      }
      else
      {
        return_code = false;
      }
    }
  }
  else
  {
    cerr << "Cant login" << endl;
  }

  FtpQuit( ftp);

  return return_code;
}

void download_core()
{
  netbuf* ftp;
  bool return_code = true;

  if( !FtpConnect( FTP_SERVER, &ftp))
  {
    return;
  }

  if( FtpLogin( FTP_USER, "", ftp))
  {
    if( FtpChdir( "pc_observer/core", ftp))
    {
      if( FtpNlst( "core.txt", "", ftp))
      {
        ifstream core_file("core.txt");
        string line;
        vector<string> core;
        while( getline( core_file, line, '\n'))
          if( !line.empty())
           core.push_back( line);

        if( !core.empty())
        {
          cout << "download core " << core.back() << endl;
          if( !FtpGet( "hyPi", core.back().c_str(), FTPLIB_IMAGE, ftp))
            cerr << "some error was occuring ... " << endl;
        }
      }
      else
      {
      }
    }
  }

  FtpQuit( ftp);
}

