cmake_minimum_required( VERSION 3.6)

  set( NAME "hyPi")

  project( ${NAME})
  set(CMAKE_CXX_STANDARD 11)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)

	find_package( libmongocxx REQUIRED)
	find_package( libbsoncxx REQUIRED)
  find_package( RapidJSON REQUIRED)

  include_directories( ../libavrdude)
  link_directories( ../libavrdude) 
  include_directories( ${RapidJSON_INCLUDE_DIRS})

  set(SOURCE 
  		main.cpp
  		arduino_watchdog.cpp
			arduino_client.cpp
			mongo.cpp
			arduino_ftp.cpp
      global.cpp
      inih/INIReader.cpp
      inih/ini.c
  	)

  add_executable( ${NAME} ${SOURCE})
  target_link_libraries( ${NAME} avrdude)
  target_link_libraries( ${NAME} usb-1.0 usb)
	target_link_libraries( ${NAME} pthread)
	target_link_libraries( ${NAME} ftp)
	target_link_libraries( ${NAME} ${LIBMONGOCXX_LIBRARIES})
	target_link_libraries( ${NAME} ${LIBBSONCXX_LIBRARIES})

