#       Makefile for fb.
#
#       @(#)Makefile 1.10 92/10/01 SMI;
#
## Location of various Shapes' files.
.DEFAULT:
	sccs get -G$@ $@

include ../../include/Makefile.macros
INCLUDES = $(INCDIR)/sdrtns.h $(ONLINEINC)libonline.h

DBX = -O
DESTDIR=
BASE	= ../../../lib/libshape
LIBLOC	= $(BASE)/bin

DFLAGS	= $(DBX) -DSVR4 -DSYSV -DDEBUG -DSH_SMALL -DWINDOWGRABBER -DCMAPGRAB -DADD_OOM_CHECKS -DSH_NO_CG5 -DOWGX 

SHINC		= -I$(OPENWINHOME)/include -I$(BASE)/include/graphics \
		  -I$(BASE)/include/graphics/di
LIBDIR		= -L$(LIBLOC) -L$(LIBLOC)/di -L$(LIBLOC)/dd \
		  -L$(LIBLOC)/dd/cg6 -L$(LIBLOC)/dd/gt \
		  -L$(LIBLOC)/dd/cg12 -L$(LIBLOC)/dd/mem \
		  -L$(LIBLOC)/dd/mem1 -L$(LIBLOC)/dd/mem8 \
		  -L$(LIBLOC)/dd/mem32 -L$(LIBLOC)/dd/cg2 \
		  -L$(BASE)/lib/libpalloc/Obj-sun4-svr4 

TSTOPTS		= -O2

PROGCPP		= $(DFLAGS) $(SHINC)
PROGCC		= $(DBX) -I$(INCDIR)

SHTOOLS = # -lShTools
USERSH  = # -lShUser
SHAPES	= -lShapes
SHMEM	= -lShMem
SHMEM1	= -lShMem1
SHMEM8	= -lShMem8
SHMEM32	= -lShMem32
SHFB	= -lShFB
SHCG2	= -lShCG2
SHGP	= -lShGP
SHCG6   = -lShCG6
PALLOC  = -lpalloc


SHLIBS= $(SHAPES) \
	$(SHFB) $(SHCG2) $(SHCG6) $(SHGT) $(SHCG12) \
	$(SHMEM) $(SHMEM1) $(SHMEM8) $(SHMEM32) $(SHCG2) \
	$(SHAPES) $(SHFB) $(SHMEM) $(MPG) $(PALLOC)

SHDEBUGLIBS = $(SHLIBS:=_d)

FBLOCKLIB = -lX11
SYSLIBS	= -lm -lelf -lnsl
LIBS	= $(SHLIBS) -L. $(FBLOCKLIB) $(SYSLIBS) $(SDLIBS)

LDLIBS	= $(LIBDIR) $(LIBS)

CFLAGS		= $(PROGCC)
CPPFLAGS	= $(PROGCPP)

.KEEP_STATE:

SIMLIBS = $(SIMDIR) -lfb -lhk
 
SIMDIR=-L/ow/graphics/dd/dlx/sim/sun4

CFLAGS += -DOWGX

CSRCS	= fbtest.c lock.c

OBJS	= $(CSRCS:.c=.o)
PROGS	= fbtest

$(PROGS) := LIBS = $(SHLIBS) -L. $(SDLIBS) $(FBLOCKLIB) $(SYSLIBS)
$(PROGS): $(OBJS)
	$(LINK.c) -o $@ $(OBJS) $(LDLIBS)

all : $(PROGS) FRC

install: all FRC
	@if [ $(DESTDIR) ]; then \
		set -x; \
		install -s $(PROGS) $(DESTDIR); \
	else \
		set -x; \
		install $(PROGS) ../../bin; \
	fi

clean:
	@ rm -f *.o $(PROGS)

info:	FRC
	sccs info

include ../../include/Makefile.end
FRC:
