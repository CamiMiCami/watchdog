#include "arduino_watchdog.h"

#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdio>
#include <chrono>
#include <thread>

#include <fcntl.h>
#include <unistd.h>
#include <limits.h>
#include <termios.h>

#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>

#include "global.h"
#include <stdarg.h>

char* progname = nullptr;
char  progbuf[PATH_MAX];
int   do_cycles;
int   verbose = 0;
int   ovsigck;
int   quell_progress = 3;

using namespace std;

bool fd_is_valid(int fd)
{
  struct stat s;

  fstat( fd, &s);

  if( s.st_nlink < 1)
    return false;

  return true;
}


ArduinoWatchdog::ArduinoWatchdog() : m_pgm(nullptr), m_fd(-1)
{
  if( !progname)
  {
    progname = new char[12];
    strcpy(progname, "upload");
    init_config();

    if( read_config("avrdude.conf"))
      std::cerr << "Error parsing update operation" << std::endl;
  }
}

ArduinoWatchdog::ArduinoWatchdog(std::string port) : m_pgm(nullptr), m_fd(-1)
{
  set_port(port);
}

ArduinoWatchdog::~ArduinoWatchdog()
{

  close();

  if( m_pgm)
  {
    if( m_pgm->teardown)
      m_pgm->teardown(m_pgm);
  }
}

bool ArduinoWatchdog::connected()
{

  if( m_fd != -1)
  {
    if( !fd_is_valid(m_fd))
    {
      close();
      m_fd = -1;
    }
  }
  if( m_fd == -1)
     open();

  return m_fd != -1;
}

void ArduinoWatchdog::set_port(std::string port)
{

  strcpy(m_port, port.c_str());

  m_pgm = locate_programmer(programmers, "arduino");

  if( m_pgm->setup)
    m_pgm->setup(m_pgm);
  m_pgm->baudrate = 57600;

  char name[128] = "m328p";

  m_part = locate_part( part_list, name);
  if( !m_part)
    std::cerr << "Cant find " << name << " as AVR controler" << std::endl;

  m_part = avr_dup_part(m_part);

  open();
}

int ArduinoWatchdog::clear()
{
  return avr_chip_erase(m_pgm, m_part);
}

int ArduinoWatchdog::upload(std::string firmware)
{
  if( !m_pgm || !m_part)
    return -1;

  if( m_fd != -1)
  {
    close();
  }

  std::ifstream f(firmware);
  if( !f.good())
    return -2;
  f.close();

  AVRMEM* sig;
  UPDATE* upd;
  LNODEID ln;
  LISTID  updates;

  unsigned char safemode_lfuse = 0xff;
  unsigned char safemode_hfuse = 0xff;
  unsigned char safemode_efuse = 0xff;
  unsigned char safemode_fuse  = 0xff;
  unsigned char safemodeafter_lfuse = 0xff;
  unsigned char safemodeafter_hfuse = 0xff;
  unsigned char safemodeafter_efuse = 0xff;
  unsigned char safemodeafter_fuse  = 0xff;

  int return_code;
  int rc;

  updates = lcreat(nullptr, 0);
  char command[9 + firmware.length()];
  sprintf(command, "flash:w:%s", firmware.c_str());

  upd = parse_op(command);
  try
  {
    if( !upd)
    {
      throw -3;
    }
    ladd(updates, upd);

    upd = dup_update(upd);
    upd->op = DEVICE_VERIFY;
    ladd(updates, upd);

    if( m_pgm->open(m_pgm, m_port) < 0)
    {
      throw -4;
    }

    std::cout << "open" << std::endl;

    m_pgm->enable(m_pgm);

    // turn off all the status leds
    m_pgm->rdy_led(m_pgm, OFF);
    m_pgm->err_led(m_pgm, OFF);
    m_pgm->pgm_led(m_pgm, OFF);
    m_pgm->vfy_led(m_pgm, OFF);

    if( !(m_pgm->initialize(m_pgm, m_part) >= 0))
    {
      throw -5;
    }

    m_pgm->rdy_led(m_pgm, ON);

    if( !(m_part->flags & AVRPART_AVR32) &&
        avr_signature(m_pgm, m_part) != 0)
      return -6;
    char signature[128] = "signature";

    sig = avr_locate_mem(m_part, signature);
    if( !sig)
    {
      throw -7;
    }
    else
    {
      int ff, zz;
      ff = zz = 1;
      for( int i = 0; i < sig->size; ++i)
      {
        if( sig->buf[i] != 0xff)
          ff = 0;
        if( sig->buf[i] != 0x00)
          zz = 0;
      }
      if( ff || zz)
      {
        throw -8;
      }
    }

    if( sig->size != 3 ||
      sig->buf[0] != m_part->signature[0] ||
      sig->buf[1] != m_part->signature[1] ||
      sig->buf[2] != m_part->signature[2])
      {
        throw -9;
      }

      rc = safemode_readfuses(&safemode_lfuse, &safemode_hfuse, &safemode_efuse, &safemode_fuse, m_pgm, m_part, 0);

      if( rc != 0 && rc != 5)
      {
        throw -10;
      }
      else
      {
        safemode_memfuses( 1, &safemode_lfuse, &safemode_hfuse, &safemode_efuse, &safemode_fuse);
      }

      if( clear())
      {
        throw -11;
      }

      //Program and Verify the chip
      for( ln = lfirst(updates); ln; ln = lnext(ln))
      {
        upd = reinterpret_cast<UPDATE*>(ldata(ln));
        if( do_op(m_pgm, m_part, upd, 0, 1))
          break;
      }

      // restore the default fuse values
    safemode_memfuses(0, &safemode_lfuse, &safemode_hfuse, &safemode_efuse, &safemode_fuse);

    // try reading the default fuse values back
    if( safemode_readfuses(&safemodeafter_lfuse, &safemodeafter_hfuse, &safemodeafter_efuse, &safemode_fuse, m_pgm, m_part, 0) != 0)
    {
      if( safemode_readfuses(&safemodeafter_lfuse, &safemodeafter_hfuse, &safemodeafter_efuse, &safemode_fuse, m_pgm, m_part, 0) != 0)
      {
        throw -12;
      }
    }
    if( safemodeafter_lfuse != safemode_lfuse)
    {
      throw -13;
    }

    if( safemodeafter_hfuse != safemode_hfuse)
    {
      throw -14;
    }

    if( safemodeafter_efuse != safemode_efuse)
    {
      throw -15;
    }

    if( safemodeafter_fuse != safemode_fuse)
    {
      throw -16;
    }
    return_code = 0;
  }
  catch(int e)
  {
    return_code = e;
  }

  m_pgm->powerdown(m_pgm);

  m_pgm->disable(m_pgm);

  m_pgm->rdy_led(m_pgm, OFF);

  m_pgm->close(m_pgm);

  open();

  return return_code;

}

int ArduinoWatchdog::open()
{

  int status;
  m_fd = ::open( m_port, O_RDWR | O_NOCTTY | O_NDELAY);
  if( m_fd == -1)
  {
    return -1;
  }

  // lock access so that another process can't also use the port
  if( flock( m_fd, LOCK_EX | LOCK_NB) != 0)
  {
    ::close(m_fd);
    return -2;
  }

  int error = tcgetattr( m_fd, &m_old_settings);
  if( error == -1)
  {
    ::close(m_fd);
    flock(m_fd, LOCK_UN);
    return -3;
  }

  memset(&m_settings, 0, sizeof(m_settings));

  m_settings.c_cflag = CS8 | 0 | IGNBRK | CLOCAL | CREAD;
  m_settings.c_iflag = IGNPAR;
  m_settings.c_oflag = 0;
  m_settings.c_lflag = 0;
  m_settings.c_cc[VMIN] = 0; // block until n bytes are received
  m_settings.c_cc[VTIME] = 0; // block until a timer expires ( n * 100 mSec)

  cfsetispeed(&m_settings, B115200);
  cfsetospeed(&m_settings, B115200);
  error = tcsetattr(m_fd, TCSANOW, &m_settings);
  if( error == -1)
  {
    tcsetattr(m_fd, TCSANOW, &m_old_settings);
    ::close(m_fd);
    flock(m_fd, LOCK_UN);
    return -4;
  }

  if( ioctl( m_fd, TIOCMGET, &status) == -1)
  {
    tcsetattr(m_fd, TCSANOW, &m_old_settings);
    flock(m_fd, LOCK_UN);
    return -5;
  }

  status |= TIOCM_DTR; // turn on DTR
  status |= TIOCM_RTS; // turn on RTS
  
  if( ioctl(m_fd, TIOCMGET, &status) == -1)
  {
    tcsetattr(m_fd, TCSANOW, &m_old_settings);
    flock( m_fd, LOCK_UN);
    return -6;
  }

  usleep(2000000);
  return 0;
}

void ArduinoWatchdog::close()
{
  int status;

  if( ioctl( m_fd, TIOCMGET, &status) == -1)
  {
    std::cerr << "unable to set port status" << std::endl;
  }

  tcsetattr( m_fd, TCSANOW, &m_old_settings);
  ::close(m_fd);

  flock( m_fd, LOCK_UN);

  m_fd = -1;
}

std::string ArduinoWatchdog::readline()
{
  int n;

  if( m_fd == -1)
    open();

  if( m_fd != -1)
  {
    std::string text = "";
    unsigned char buf[512];
    chrono::high_resolution_clock::time_point t1 = chrono::high_resolution_clock::now(); 
    while( !(n = ::read(m_fd, buf, 512)))
    {
      chrono::high_resolution_clock::time_point t2 = chrono::high_resolution_clock::now();
      if( chrono::duration_cast<chrono::seconds>(t2 - t1).count() > 10)
      {
        return "-1";
      }
      this_thread::sleep_for(chrono::milliseconds(200));
    }
    do
    {
      buf[n-1] = '\0';
      text += reinterpret_cast<char*>(buf);
      sleep(0.1);
    }while( (n = ::read(m_fd, buf, 512)) > 0);
    return text;
  }
  return "";
}

void ArduinoWatchdog::read_clear()
{
  int n;
  if( m_fd == -1)
    open();
  if( m_fd != -1)
  {
    unsigned char buf[512];
    while( ::read(m_fd, buf, 512))
      ;
  }
}

void ArduinoWatchdog::write(std::string command)
{

  if( m_fd != -1)
  {
    ::write( m_fd, command.c_str(), command.length());
//    std::cout << "Command: " << command << " send" << std::endl;
  }
}

void init_avrdude()
{
  
  if( !progname)
  {
    progname = new char[12];
    strcpy(progname, "upload");
    init_config();

    if( read_config("avrdude.conf"))
      std::cerr << "Error parsing update operation" << std::endl;
  }
}

void release_avrdude()
{
  if( progname)
  {
    delete [] progname;
    progname = nullptr;
  }
}

