#ifndef ARDUINO_FTP_
#define ARDUINO_FTP_


#define FTP_SERVER "otto"
#define FTP_USER   "anonymous"

void ftp_init();

bool download_firmware();
void download_core();

#endif // ARDUINO_FTP_
