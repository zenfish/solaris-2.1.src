#
#static  char sccsid[] = "@(#)Makefile 1.23 92/10/01 Copyr 1990 Sun Micro";
#
.DEFAULT:
	sccs get -G$@ $@
include ../../include/Makefile.macros
INCLUDES = $(INCDIR)/sdrtns.h $(ONLINEINC)libonline.h
DBX = -O
DESTDIR =
BASE	= ../../../lib/libshape
LIBLOC	= $(BASE)/bin
OPENWINHOME = /usr/openwin
SHINC		= -I$(OPENWINHOME)/include -I$(BASE)/include/graphics \
		-I$(BASE)/include/graphics/di 
LIBDIR		= -L$(LIBLOC) -L$(OPENWINHOME)/lib

LOCAL_INCLUDES= auto.h cg6fbc.h create_colors.h lego-fbc-reg.h sdrtns.h cg6reg.h \
	create_cosine.h lego-fhc-reg.h sundiag_rpcnums.h cg6tec.h create_grid.h \
	lego.h wings.h cg6thc.h create_sine.h macro.h cg6var.h fbio.h render_main.h

SRCS = cg6.c test_boat.c path.c test_cmap.c test_cursor.c test_fb.c test_lines.c\
	test_db.c test_font.c map.c dbuf.c sine.c render_main.c color_map.c transform.c lock.c

OBJS=	$(SRCS:.c=.o)
PROG= cg6test

SHAPES	= -lShapes
SHMEM	= -lShMem
SHMEM1	= -lShMem1
SHMEM8	= -lShMem8
SHMEM32	= -lShMem32
SHFB	= -lShFB
SHGP	= -lShGP
SHCG6   = -lShCG6
PALLOC  = -lpalloc
SUNOSI  = -lSunOSI
XLIB	= -lX11
SDTEST  = ../../lib/libtest.a 
SDONLINE = ../../../lib/libonline.a 

CFLAGS 		= $(SHINC) $(DBX) -DSYSV

CPPFLAGS	= $(PROGCPP)

.KEEP_STATE:

cg6test: $(LOCAL_INCLUDES) $(OBJS)
	$(CC) -o cg6test $(OBJS) $(LIBDIR) $(SHAPES) $(SHFB) \
	$(SHCG6) $(SHGT) $(SHCG12) $(SHMEM) $(SHMEM1) $(SHMEM8) $(SHMEM32)\
	$(SHCG2) $(SHAPES) $(SHFB) $(SHMEM) $(MPG) $(PALLOC) $(XLIB) \
	$(SDTEST) $(SDONLINE) -lelf -lnsl -lm -lcps

all: $(PROG) FRC

install: all FRC
	@if [ $(DESTDIR) ]; then \
	    set -x; \
	    install -s $(PROG) $(DESTDIR); \
	else \
	    set -x; \
	    install $(PROG) ../../bin; \
	fi
		
clean:
	@ rm -f *.o $(PROG)
 
info:	FRC
	sccs info
 
include ../../include/Makefile.end

FRC:

