#
# @(#)Makefile	1.6	92/04/21 SMI
#
#	Copyright (c) 1988-1992 Sun Microsystems Inc
#	All Rights Reserved.
#
# Makefile for NIS+ server utility commands
#

PROG=	nisadm   nisctl   nisstat   nisshowcache   nisupdkeys   nisping nissetup
SRCS=	nisadm.c nisctl.c nisstat.c nisshowcache.c nisupdkeys.c nisping.c
OBJS=	nisadm.o nisctl.o nisstat.o nisshowcache.o nisupdkeys.o nisping.o

include $(SRC)/cmd/Makefile.cmd

ROOTNSLIB=	$(ROOT)/usr/lib/nis
ROOTNSPROG=	$(PROG:%=$(ROOTNSLIB)/%)
TXTS=		nissetup.sh

LDLIBS += -lnsl

all: $(PROG)

install: all $(ROOTNSLIB) $(ROOTNSPROG)

$(ROOTNSLIB):
	$(INS.dir)

$(ROOTNSLIB)/%: %
	$(INS.file)

clean:
	-$(RM) $(OBJS)

nissetup: nissetup.sh
	cp nissetup.sh nissetup
	chmod 755 nissetup

include $(SRC)/cmd/Makefile.targ
