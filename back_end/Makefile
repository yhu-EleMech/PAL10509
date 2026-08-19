# Version 1.21
# NOTE: remove any white space at the end of each line
include Config.mk

# define the executable file
EXE = portalogic

#################### Architecture ####################
arch := $(shell gcc -dumpmachine)
ifeq ($(arch),x86_64-linux-gnu)
	32_BIT_CPU = 0
else
	32_BIT_CPU = 1
endif

# .c: gcc; .cpp/.cc: g++
# ccache: faster make after clean
CC = g++

#################### Compiler Flags ####################
# -g: allows the use of gdb for finding seg faults: gdb ./main.out ; print [VALUE] ; list ; quit
# -pedantic turns on all compiler warnings
# -Wall turns on most, but not all, compiler warnings
# -v verbose displays more compiler debugging information
# -Wno-write-strings: gets rid of this warning: deprecated conversion from string constant to ‘char*’ [-Wwrite-strings]
# -O#: optimizer, makes code faster by disabling debugging features; 3 is fastest
# -j #: make # files at the same time (1 for each core, found with lscpu)
CFLAGS = -Wall -O3
CFLAGS += -DBOOST_LOG_DYN_LINK -DBOOST_BIND_GLOBAL_PLACEHOLDERS

CFLAGS += -std=c++17
CFLAGS += -I/home/elemech/github/pistache/include/
# ifeq ($(32_BIT_CPU),1)
# 	CFLAGS += -m32 -std=c++11
# else
# 	CFLAGS += -m64 -O3 -std=c++17
# endif

#################### define library paths, start with -L ####################
LFLAGS = -L/usr/local/lib -L/usr/lib
ifeq ($(32_BIT_CPU),1)
	LFLAGS += -L32_lib -L/usr/lib/i386-linux-gnu -L/lib/i386-linux-gnu
else
	LFLAGS += -L64_lib -L/usr/lib/x86_64-linux-gnu -L/lib/x86_64-linux-gnu
endif

LFLAGS += -L/home/elemech/github/pistache/prefix/lib/arm-linux-gnueabihf
#################### define libraries (.so, .a) to link into executable ####################
# start with -l, don't put lib in the name or an extension
# Boost
LIBS = -lboost_system -lboost_thread -lboost_timer
# Boost Logging
LIBS += -DBOOST_LOG_DYN_LINK -lboost_log_setup -lboost_log -lpthread -DBOOST_BIND_GLOBAL_PLACEHOLDERS
# MySQL
LIBS += -lmysqlclient -lmysqlcppconn
# YAML Parser
LIBS += -lyaml-cpp
# Atomic
LIBS += -latomic
# libModbus
ifeq ($(MODBUS_USED),1)
	LIBS += -lmodbus
endif
# Restclient
ifeq ($(RESTCLIENT_USED),1)
	LIBS += -lrestclient-cpp -lcurl
endif
# libplctag
ifeq ($(PLCTAG_USED),1)
	LIBS += -lplctag
endif

LIBS +=  -I/usr/include/hidapi/  -lhidapi-libusb
#################### define the C source files ####################
# Common
SRCS = src/main.cpp src/events.cpp src/events_other.cpp src/events_error.cpp src/events_sequence.cpp src/ping.cpp src/logging.cpp src/mysql_db.cpp src/yaml.cpp
DEFINES =
# Matrix Display
ifeq ($(MATRIX_DISPLAY_USED),1)
	SRCS += src/mo_lvk204-25.cpp
	DEFINES += -DMATRIX_DISPLAY_USED
endif
# Custom Printer
ifeq ($(PRINTER_USED),1)
	SRCS += src/tg2460.cpp
	DEFINES += -DPRINTER_USED
endif
# ePort
ifeq ($(EPORT_USED),1)
	SRCS += src/eport_edge.cpp
	DEFINES += -DEPORT_USED
endif
# Modbus
ifeq ($(MODBUS_USED),1)
	SRCS += src/libmodbus.cpp
	DEFINES += -DMODBUS_USED
endif
# Restclient
ifeq ($(RESTCLIENT_USED),1)
	SRCS += src/restclient.cpp
	DEFINES += -DRESTCLIENT_USED
endif
# Sampler
ifeq ($(SAMPLER_USED),1)
	SRCS += src/sampler.cpp
	DEFINES += -DSAMPLER_USED
endif
# Stream Events
ifeq ($(STREAM_EVENTS_USED),1)
	SRCS += src/stream_events.cpp
	DEFINES += -DSTREAM_EVENTS_USED
endif
# libplctag
ifeq ($(PLCTAG_USED),1)
	SRCS += src/plctag.cpp
	DEFINES += -DPLCTAG_USED
endif
# ethernet socket
ifeq ($(ETH_SOCKET_USED),1)
	SRCS += src/eth_socket.cpp
	DEFINES += -DETH_SOCKET_USED
endif
# websocket
ifeq ($(WEB_SOCKET_USED),1)
	SRCS += src/web_socket.cpp
	DEFINES += -DWEB_SOCKET_USED
endif

# Serial
ifeq ($(MATRIX_DISPLAY_USED),1)
	SRCS += src/serial_comm.cpp
else ifeq ($(EPORT_USED),1)
	SRCS += src/serial_comm.cpp
else ifeq ($(SAMPLER_USED),1)
	SRCS += src/serial_comm.cpp
endif

# define the C object files
OBJS = $(addprefix obj/, $(notdir $(SRCS:.cpp=.o)))

#################### make ####################
all: $(EXE)


$(EXE): $(OBJS)
	$(CC) $(CFLAGS) -o $(EXE) $(OBJS) $(LFLAGS) $(LIBS)
	
# this is a suffix replacement rule for building .o's from .c's
# it uses automatic variables $<: the name of the prerequisite of
# the rule(a .c file) and $@: the name of the target of the rule (a .o file)
# (see the gnu make manual section about automatic variables)
obj/%.o: src/%.cpp
	$(CC) $(CFLAGS) $(DEFINES) -c $< -o $@

clean:
	$(RM) obj/*.o *~ $(EXE) rest/*.pyc

cleaner:
	$(RM) obj/*.o *~ $(EXE) rest/*.pyc
	ccache -C

# \/ \/ This Last Blank Line Is Needed For Make To Run \/ \/
