#
# ident	"@(#)hostrfs.mk	1.1	90/08/07 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

ROOT =
TESTDIR = .
INSDIR = $(ROOT)/etc/fs/rfs
INC = $(ROOT)/usr/include
INCSYS = $(ROOT)/usr/include
INS = install
CFLAGS = -O -s
LDFLAGS = -lnsl -ldl_stubs -ltcpip -lstraddr -lnsl
FRC =
SRCDIR = .

all: hostrfs

hostrfs: hostrfs.c \
	$(INCSYS)/sys/types.h \
	$(INCSYS)/sys/socket.h \
	$(INC)/stdio.h \
	$(INC)/netdb.h \
	$(FRC)
	if [ x$(CCSTYPE) = xCOFF ] ; \
	then \
		$(CC) -I$(SRCDIR) -I$(INC) -I$(INCSYS) $(CFLAGS) -o $(TESTDIR)/hostrfs hostrfs.c $(LDFLAGS) $(SHLIBS) ; \
	else \
		$(CC) -I$(SRCDIR) -I$(INC) -I$(INCSYS) $(CFLAGS) -o $(TESTDIR)/hostrfs hostrfs.c $(LDFLAGS) $(SHLIBS) ; \
	fi

install: all
	@if [ ! -d $(ROOT)/etc/fs ]; \
		then \
		mkdir $(ROOT)/etc/fs; \
		fi;
	@if [ ! -d $(INSDIR) ]; \
		then \
		mkdir $(INSDIR); \
		fi;
	@if [ ! -d $(ROOT)/usr/lib/fs ]; \
		then \
		mkdir $(ROOT)/usr/lib/fs; \
		fi;
	@if [ ! -d $(ROOT)/usr/lib/fs/rfs ]; \
		then \
		mkdir $(ROOT)/usr/lib/fs/rfs; \
		fi;
	$(INS) -f $(INSDIR) -m 0555 -u bin -g bin $(TESTDIR)/hostrfs
	$(INS) -f $(ROOT)/usr/lib/fs/rfs -m 0555 -u bin -g bin $(TESTDIR)/hostrfs

clean:
	rm -f *.o

clobber: clean
	rm -f $(TESTDIR)/hostrfs

lint:
	lint -I$(SRCDIR) -I$(INC) -I$(INCSYS) hostrfs.c
FRC:
