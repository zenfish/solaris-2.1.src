VROOT	= ../../../vroot

LOCAL_HDRS=  ../defs.h $(VROOT)/report.h $(VROOT)/vroot.h
HDRS	= ../default.mk
HDRDIR	= $(DESTDIR)/usr/include/make

TARGET_RELEASE = 5.0

MAKE-4.1 = /usr/bin/make
MAKE-5.0 = /usr/ccs/bin/make
MAKE = ${MAKE-${TARGET_RELEASE}}

CPPFLAGS-4.1  = -I.. -I$(VROOT) -DSUNOS4_1
CPPFLAGS-5.0  = -I.. -I$(VROOT) -DSUNOS4_AND_AFTER -DSYSV
CPPFLAGS = ${CPPFLAGS-${TARGET_RELEASE}}
CPPFLAGS += -DPARALLEL -DPARALLEL_FEATURE -DCOMPILING_MAKESH
${NSE_OBJS} := CPPFLAGS += -I../../4.1

COPTS-g = -g
COPTS	= -O
CFLAGS = $(COPTS${DBX})

LINK_LIBS	= $(VROOT)/vroot.a
LIBS		= -lrpcsvc -lnsl


# SOURCES are common to make, makesh, and pmake.
#
MAKE_OBJS = 	ar.o \
		doname.o \
		dosys.o \
		files.o \
		globals.o \
		implicit.o \
		macro.o \
		makesh.o \
		misc.o \
		parallel.o \
		read.o \
		read2.o \
		rep.o \
		state.o

NSE_OBJS = 	depvar.o nse.o nse_printdep.o 

MAKE_OBJS :=  SOURCE_DIR = ..
NSE_OBJS :=  SOURCE_DIR = ../../cmn.src

.INIT: $(HDRS) $(LOCAL_HDRS)

makesh:  $(MAKE_OBJS) $(NSE_OBJS) ${LINK_LIBS}
	${LINK.c} -o $@ $(MAKE_OBJS) $(NSE_OBJS) $(LINK_LIBS) $(LIBS) 

%.o:	../%.c
	${COMPILE.c} $<

%.o:	../../cmn.src/%.c
	${COMPILE.c} $<

