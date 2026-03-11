#
# @(#)Makefile 1.8 91/04/19
#
# Owlogin Makefile
#


# REMIND: no Makefile.cfg
#SRCDOT=/usr/xnews/src-sparc/usr.bin/xnews/xnews
#include ${SRCDOT}/Makefile.cfg

INCLUDEDIR=${OPENWINHOME}/include
LIBDIR=${OPENWINHOME}/lib


SRC = \
	auth.c \
	console.c \
	defaults.c \
	error.c \
	focus.c \
	getty.c \
	greet.c \
	help.c \
	info.c \
	login.c \
	mach_sun3.c \
	mach_sun3x.c \
	mach_sun4.c \
	mach_sun4c.c \
	main.c \
	mitauth.c \
	saver.c \
	screen.c \
	server.c \
	session.c \
	sunauth.c \
	util.c \
	ws_info.c


OBJ=${SRC:.c=.o}

HEADERS	= \
	misc.h

BITMAPS = 

MISC 	= Readme Makefile

PROGRAM = owlogin
OLGXINC = ${INCLUDEDIR}
LIBS    = -lxview -lolgx -lXmu -lXau -lX11 -lrpcsvc
LINTLIBS= \
	${OPENWINHOME}/lib/lint/llib-lX11.ln \
	${OPENWINHOME}/lib/lint/llib-lXau.ln \
	-lc

# Prevent the environment's LD_LIBRARY_PATH from altering the shared
# libraries required by the resulting binary
LD_LIBRARY_PATH =

CMETHOD= -O
CPPFLAGS= $(DEFINES) $(INCLUDES)
CFLAGS	= $(CMETHOD)
DEFINES = 
INCLUDES= -I$(INCLUDEDIR)
LDFLAGS = -L$(LIBDIR)
LINTFLAGS=$(INCLUDES) -DTCPCONN
MALLOCDEBUGOBJ=
MALLOCDEBUGFLAGS=

auth.o := DEFINES += -DTCPCONN

all: $(PROGRAM)

# Debugging version.  Note: Makefile.cfg changes CMETHOD to -g,
# so we don't have to.
debug: $(PROGRAM)
debug := CMETHOD = -g			# REMIND: no Makefile.cfg
debug := DEFINES += -DDEBUG

debugui: debug
debugui := DEFINES += -DDEBUGUI

saber_obj := DEFINES += -DTCPCONN -DDEBUGUI -DDEBUG
saber_obj:
	#load $(CPPFLAGS) $(HEADERS) $(SRC) \
	-L$(LIBDIR) $(LIBS)

# Malloc-debugging version.  Compile a debugging version, but also add
# the debugging version of malloc and turn 
mdebug: debug
mdebug := MALLOCDEBUGOBJ = /usr/lib/debug/malloc.o
mdebug := CPPFLAGS += -DMALLOCDEBUG=2

# REMIND: move "owlogin" to "owlogin-" to prevent overwriting the binary.
# This should be removed eventually.
install: $(PROGRAM)
	-${MV} ${BINDIR}/${PROGRAM} ${BINDIR}/${PROGRAM}-
	$(BINSTALL) $(PROGRAM) $(BINDIR)

clean:
	rm -f $(OBJ) $(PROGRAM) owlogin.dist*

$(PROGRAM): $(BITMAPS) $(HEADERS) $(OBJ) 
	${CC} $(CFLAGS) $(LDFLAGS) -o $(PROGRAM) \
	$(OBJ) $(MALLOCDEBUGOBJ) $(LIBS)

lint:
	lint $(LINTFLAGS) $(DEFINES) $(SRC) $(LINTLIBS)

tags: FRC
	ctags -tw *.[ch]

dist: $(PROGRAM) README owlogin.8 owsession
	rm -f owlogin.tar owlogin.tar.Z owlogin.tar.Z.uu
	tar cvf owlogin.tar owlogin README owlogin.8 owsession
	compress owlogin.tar
	uuencode owlogin.tar.Z owlogin.tar.Z > owlogin.tar.Z.uu
	rm -f owlogin.tar.Z

FRC:

.KEEP_STATE:
