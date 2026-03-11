#
# Copyright (c) 1991 by SunSoft, Inc.
#
# lib/nametoaddr/switch
#
# Creates switch.so.1 that is recommended to be the only
# nametoaddr lib for all the inet family transports in the
# /etc/netconfig file. It calls the libnsl routines __switch_gethostbyYY()
# that follow the policy described in the /etc/nsswitch.conf.
# This is to maintains consistency between netdir host/service
# lookup policy and gethostbyYY lookup policy.
#
# WARNING FOR DEVELOPERS:
# This library is built using source under /usr/src/lib/nametoaddr/tcpip;
# or, in the NSE language, under :src:lib.install:nametoaddr:tcpip.
#
LIBRARY= libswitch.a
VERS= .1

OBJECTS= tcpip.o

# include library definitions
include ../../Makefile.lib

# set exclusively to avoid libswitch.so being built up.
# do not change ordering of includes and DYNLIB
DYNLIB= switch.so$(VERS)
LIBLINKS= switch.so

CPPFLAGS += -DSWITCH
LINTFLAGS=
LDLIBS = -lnsl -lsocket -lc

LIBS += $(DYNLIB)

.KEEP_STATE:

objs/%.o profs/%.o pics/%.o: ../tcpip/%.c
	$(COMPILE.c) -o $@ $<

all: $(LIBS)

install: $(ROOTLIBS) $(ROOTLINKS)

# include library targets
include ../../Makefile.targ
