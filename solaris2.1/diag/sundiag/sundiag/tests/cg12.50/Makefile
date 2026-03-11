#ifndef lint
#static  char sccsid[] = "@(#)Makefile 1.13 92/10/01 Copyr 1990 Sun Micro";
#endif

# Makefile for Egret System Diagnostics

.DEFAULT:
	$(SCCS) get $(@F)

include ../../include/Makefile.macros
REV=
# specify "REV=" if built for 4.0.X

DESTDIR=

DBX=-O
# specify DBX=-g for dbx version

SYSV=-DSYSV
#specify System V flag to pick correct header files for Mars.

INC=inc
TEST_IMAGES=	cg12.data cg12.data.gsxr
TARGETS=	cg12 $(TEST_IMAGES)
ONLINEDIR  = ../../../lib
ONLINELIB = $(ONLINEDIR)/libonline.a
SDLIBS = ../../lib/libtest.a

#sources & objectS
SRCS=		cg12.c\
		sb_testlist.c\
		timestamp.c\
		catch_signals.c\
		getfname.c\
		pr_test.c\
		desktop.c\
		chksum.c\
		msg.c\
		xf.c\
		lines.c\
		clip_hid.c\
		dsp.c\
		poligons.c\
		sram_dram.c\
		shad.c\
		video_mem.c\
		lut.c\
		animation.c\
		depth_cueing.c\
		gpsi_3D_lines.c\
		gpsi_3D_poligons.c\
		gpsi_animation.c\
		gpsi_clip_hid.c\
		gpsi_depth_cueing.c\
		gpsi_shad.c\
		gpsi_uti.c\
		gpsi_xf.c\
		patterns.c\
		do_animation.c\
		shaded_cylinder.c\
		textured_hexnut.c\
		disks.c\
		picktest.c \
		wait3.c \
		rindex.c \
		random.c \
		usleep.c \
		stubs.c

OBJS=	$(SRCS:.c=.o)


# commands
SCCS=		/usr/ccs/bin/sccs
RM=		/bin/rm -f
ED=		/bin/ed
CP=		/bin/cp
ED=		/bin/ed
CPP=		/usr/ccs/lib/cpp -E
LINT=		lint

# system include directory
STDINCL= 
#/usr/include

# used during development to include new or modified include files
DEVEL_INCLPATH=

# used during development to include new or modified include files
DEVEL_LIBPATH=

# sundiag test lib
#SUNDIAG_LIBS= -L$(TESTDIR) -L$(ONLINEDIR)
SUNDIAG_LIBS= $(ONLINELIB) $(SDLIBS)

# compilation flags
DEFINES=
INCLUDES= -I. -I./include -I$(INCDIR) -I/usr/openwin/include

CFLAGS= $(FLOAT) $(DBX) $(SYSV)
CPPFLAGS = $(INCLUDES) $(DEFINES)
CPPFLAGS_DEP = $(INCLUDES) -I$(INCDIR) -I$(ONLINEINC) $(DEFINES)
LDFLAGS= $(DEBUG) $(DBX) -L../../../lib/usr.lib/bin  \
	-L/usr/openwin/lib
ASDEFS=   -D__STDC__ -D_ASM $(CPPFLAGS)
ASFLAGS=  -P $(ASDEFS)

LINT_FLAGS= -abh $(INCLUDES) -I$(INCDIR) -I$(ONLINEINC) $(DEFINES)

LIBS= $(SDLIBS) $(ONLINELIB) -lelf -lsunwindow -lpixrect -lm \
	-lnsl -lX11 _setjmp.o

#LINT_LIB_PATH= /usr/lib/lint
LINT_LIBS= 
SUBDIR= include 
	   
cg12:	$(OBJS) _setjmp.o
		$(CC) $(LDFLAGS) $(OBJS) -o cg12 $(LIBS)

inc:  
	@for i in $(SUBDIR); do (set -x; cd $$i; make); done; 

all: $(INC) $(TARGETS)

install: all FRC
	@if [ $(DESTDIR) ]; then \
	    set -x; \
	    install -s $(TARGETS) $(DESTDIR); \
	else \
	    set -x; \
	    install $(TARGETS) ../../bin; \
	fi

lint:	$(SRCS) $(LINT_LIBS)
	$(LINT) $(LINT_FLAGS) $(SRCS) $(LINT_LIBS)

clean:
	$(RM) *.o $(TARGETS) core *~ #* 

# @for i in $(SUBDIR); do (set -x; cd $$i; make clean); done

info: FRC
	$(SCCS) info

depend: $(SRCS)
	$(RM) makedep eddep
	for i in $(SRCS) ; do \
	    ( $(CPP) -M $(CPPFLAGS_DEP) $$i >> makedep ); \
	    echo `basename $$i .c`.h: $$i >> makedep ; \
	done
	echo '/^# DO NOT DELETE THIS LINE/+2,$$d' >eddep
	echo '$$r makedep' >>eddep
	echo 'w' >>eddep
	$(CP) Makefile Makefile.bak
	$(ED) - Makefile < eddep
	echo '# DEPENDENCIES MUST END AT END OF FILE' >> Makefile
	echo '# IF YOU PUT STUFF HERE IT WILL GO AWAY' >> Makefile
	echo '# see make depend above' >> Makefile
	$(RM) eddep makedep

cg12.o: cg12.c esd.h strings.h cg12.h $(INCDIR)/sdrtns.h $(ONLINEINC)/libonline.h
	$(CC) $(INCLUDES) -I$(INCDIR) -I$(ONLINEINC) $(CFLAGS) -c cg12.c

_setjmp.o: _setjmp.s
	$(AS) $(ASFLAGS) _setjmp.s

FRC:

include ../../include/Makefile.end

# DO NOT DELETE THIS LINE -- make depend uses it
# DEPENDENCIES MUST END AT END OF FILE

