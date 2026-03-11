#
#ident	"@(#)Makefile	1.11	92/08/20 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/nametoaddr/tcpip/Makefile
#
# WARNING FOR DEVELOPERS:
# The source in here is also used by /usr/src/lib/nametoaddr/switch;
# or, in the NSE language, by :src:lib.install:nametoaddr:switch to
# build switch.so. Any changes done here should be followed by a build
# of /usr/src/lib/nametoaddr/Makefile and test of switch.so.
#
LIBRARY= libtcpip.a
VERS= .1

OBJECTS= tcpip.o file_db.o

# include library definitions
include ../../Makefile.lib

# set exclusively to avoid libtcpip.so being built up.
# do not change ordering of includes and DYNLIB
DYNLIB= tcpip.so$(VERS)
LIBLINKS= tcpip.so

# See below.
PSLIB= $(DYNLIB).ps
ROOTETCLIB = $(ROOT)/etc/lib
ROOTPSLIB =  $(ROOTETCLIB)/$(DYNLIB)
ROOTPSLINK = $(ROOTETCLIB)/$(LIBLINKS)

$(ROOTPSLIB) := FILEMODE= 755

$(ROOTETCLIB)/%: %.ps
	$(INS.rename)

TXTS= tcpip.mk
CPPFLAGS +=
LINTFLAGS=
LDLIBS += -lnsl -lc

LIBS += $(DYNLIB)

.KEEP_STATE:

all: $(TXTS) $(LIBS) $(PSLIB)

# Generate a version that does not have
# a declared dependency on libc. This version
# is installed on the usr file system, and
# installed on the root directory /usr/lib
# in the case of diskless clients and hosts
# that mount /usr over NFS. When installed
# on the root file system it is renamed tcpip.so.
# Part of the diskless booting changes.
$(PSLIB): pics $$(PICS)
	$(LD) -o $@ -dy -G $(DYNFLAGS) $(PICS)
	$(POST_PROCESS_SO)

# note conditional assignment below
install: all $(ROOTLIBS) $(ROOTLINKS) $(ROOTPSLIB) $(ROOTPSLINK)

$(ROOTPSLINK): $(ROOTPSLIB)
	$(INS.liblink)

# include library targets
include ../../Makefile.targ

# to avoid make warnings, this conditional assignment must
# follow the include of Makefile.targ
$(ROOTPSLIB) $(ROOTPSLINK)	:= ROOTLIBDIR=$(ROOTETCLIB)
