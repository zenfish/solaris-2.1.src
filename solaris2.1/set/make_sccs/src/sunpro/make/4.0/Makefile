#
# @(#)Makefile 1.14 87/12/21 SMI; Remotely from S5R2 1.7
#
NSEPATH=../../../..

include ${NSEPATH}/master.Makefile

# MAKE needs to be /usr/bin/make because make is being built. If there
# is a copy already in either of the sub directories,  it will dump core
# when it tries to write over itself
MAKE = /usr/bin/make 

MAKEDIR-3.4 = /bin
MAKEDIR-4.0 = /usr/bin
MAKEDIR     = ${DESTDIR}${MAKEDIR-${TARG_RELEASE}}
RMAKEDIR-4.0 = /usr/nse/unix
RMAKEDIR    = ${DESTDIR}${RMAKEDIR-${TARG_RELEASE}}
VROOT 	    = ../../vroot
LIBS        = ${VROOT}/vroot.a

CPPFLAGS-3.4 = -I${VROOT} -DNSE
CPPFLAGS-4.0 = -I${VROOT} -DV4_0 -DNSE
CPPFLAGS     = ${CPPFLAGS-${TARG_RELEASE}}

SOURCES = ar.c doname.c dosys.c files.c macro.c main.c misc.c read.c state.c \
	  rep.c 

CMN_SRC_DIR = ../cmn.src
NSE_SRCS    = depvar.c nse.c nse_printdep.c
NSE_OBJS    = ${NSE_SRCS:.c=.o}
${NSE_OBJS} := CPPFLAGS += -I../4.0

OBJECTS     =  $(SOURCES:.c=.o)
MOBJECTS    = makesh.o dosys.o misc.o

all:  make

parallel: make makesh

parallel:= CFLAGS += -DPARALLEL
parallel:= RPCLIB = -lrpcsvc

debug:= CFLAGS += -DDEBUG

debug: parallel

make:	${NSE_OBJS} $(OBJECTS) $(LIBS)
	$(CC) -o make $(LDFLAGS) $(OBJECTS) ${NSE_OBJS} $(LIBS) $(RPCLIB)

%.o:  ${CMN_SRC_DIR}/%.c
	${COMPILE.c} $<


makesh:	$(MOBJECTS) $(LIBS)
	$(CC) -o makesh $(LDFLAGS) $(MOBJECTS) $(LIBS)

install: make
	install -d ${MAKEDIR}
	install -s make ${MAKEDIR}
	install -d ${RMAKEDIR}
	install -s make ${RMAKEDIR}

rinstall: make
	install -d ${RMAKEDIR}
	install make ${RMAKEDIR}

clean:
	-rm -f $(OBJECTS) makesh.o a.out core errs make makesh ${AUX}

tags:	FRC
	ctags *.[ch]

FRC:

lint:	make.ln makeshx.ln

make.ln:$(SOURCES:.c=.ln)
	lint $(SOURCES:.c=.ln)

makeshx.ln: makesh.ln dosys.ln misc.ln
	lint makesh.ln dosys.ln misc.ln

lint_parallel: lint

lint_parallel := CPPFLAGS += -DPARALLEL
