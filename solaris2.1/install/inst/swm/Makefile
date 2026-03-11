#
# Makefile for unbundled package maintenance software
#
# You can build for either a BSD-based or SVR4-based
# system by specifying TARG={svr4,bsd} on the make
# command line.  You get bsd by default.
#
# @(#)Makefile 1.13 92/08/10
#
DESTDIR = 

BIN = swm

OPTFLAG = -g
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992
DEBUG =
SVR4 = -DSVR4
ANSI = -Xa
INCL =
FLAGS =

CPPFLAGS += $(DEBUG) $(SVR4) $(ANSI) $(INCL) $(FLAGS)
CFLAGS += $(OPTFLAG)
LIBS = -lintl -lnsl -lsocket -ladm -lkvm
TTYLIBS = -lcurses -ltermlib
LDFLAGS =

HDRS = hash.h defs.h software.h

SRCS = admin.c disk.c subr.c main.c select.c software.c \
	load.c hash.c host.c mount.c pkgexec.c proc.c
OBJS = $(SRCS:%.c=%.o)

TTYSRCS = tty_menu.c tty_select.c tty_subr.c tty_host.c tty_admin.c tty_file.c
TTYOBJS = $(TTYSRCS:%.c=%.o)

.KEEP_STATE:

all:	$(BIN)

$(BIN): $(OBJS) $(TTYOBJS)
	$(LINK.c) -o $(BIN) $(OBJS) $(TTYOBJS) $(LDPATH) $(TTYLIBS) $(LIBS)

strip:
	strip $(BIN)
	mcs -d $(BIN)
	mcs -a ${MCSSTRING} $(BIN)

install:	$(BIN)
	install -d $(DESTDIR)
	install -m 0755 $(BIN) $(DESTDIR)

lint:
	$(LINT.c) $(LIBS) $(TTYLIBS) $(SRCS) $(TTYSRCS) >lint.out 2>&1

clean:
	rm -f $(BIN) $(OBJS) $(TTYOBJS)

cstyle:
	cstyle $(SRCS) $(TTYSRCS) $(HDRS) >cstyle.out 2>&1
