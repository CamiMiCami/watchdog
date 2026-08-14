#include "global.h"
#include <unistd.h>
#include <limits.h>

using namespace std;

string do_readlink( const string& path)
{

  char buff[256];
  ssize_t len = ::readlink(path.c_str(), buff, sizeof(buff)-1);
  if (len != -1) 
	{
    buff[len] = '\0';
    return std::string(buff);
  }
  /* handle error condition */
}

