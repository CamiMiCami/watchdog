#ifndef ARDUINO_WATCHDOG
#define ARDUINO_WATCHDOG

#include <string>

extern "C"{
  #include <avrdude.h>
  #include <config.h>
  #include <avr.h>
  #include <lists.h>
  #include <par.h>
  #include <safemode.h>
  #include <update.h>
}

#include <termios.h>

class ArduinoWatchdog
{
	public:
		ArduinoWatchdog();
		ArduinoWatchdog(std::string port);
		~ArduinoWatchdog();

		bool connected();

		void set_port(std::string port);

		int clear();
		int upload(std::string firmware);

		int open();
		void close();
		std::string readline();
    void read_clear();
		void write(std::string command);
		
		std::string command(std::string command);


	protected:

		PROGRAMMER*     m_pgm;
		struct avrpart* m_part;
		char            m_port[128];
		int             m_fd;
		struct termios  m_settings;
		struct termios  m_old_settings;
};

void init_avrdude();
void release_avrdude();

extern char* progname;
extern char  progbuf[PATH_MAX];
extern int   do_cycles;
extern int   verbose;
extern int   ovsigckl;
extern int   quell_progress;

#endif
