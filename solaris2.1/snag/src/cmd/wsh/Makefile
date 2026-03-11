#
#ident	"@(#)Makefile	1.16	92/09/01 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#
# cmd/wsh/Makefile
#
PROG=		wsh
TXTS=
SVR4_FLAG=	-DSVR4

OBJECTS=	main.o     tcl.o     method.o     xlate.o    \
		parser.o   db.o	     panel.o	  menu.o \
		frame.o    disp_env.o

SRCS=		$(OBJECTS:.o=.c)

include ../Makefile.cmd

# where to find the header files
INCTCL=		../../lib/libtcl
RELATED  =	../../classes/lib/libadmdb
CPPFLAGS=	$(SVR4_FLAG) -I. -I$(INCTCL) $(RELATED:%=-I%) \
		-I$(OPENWINHOME)/include $(CPPFLAGS.master)

# what the libraries are
LIBTCLDIR=	../../lib/libtcl
LIBTCL=		$(LIBTCLDIR)/libtcl.a
LIBUTILDIR=	../../classes/lib/libadmutil
LIBUTIL=	-L$(LIBUTILDIR) -ladmutil -lgen
LIBS_OW=	-L$(OPENWINHOME)/lib -lxview -lolgx -lX11
LIBSADM=	-ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc
LIBSSVR4=	-lsocket -lnsl
LIBINTL=	-lintl
LIBDBDIR=	../../classes/lib/libadmdb
LIBDB=		-L$(LIBDBDIR) -ladmdb

# Strip $ROOT off the library location so run path will be of use.
ADMINCLASSLIBDIR = $(ROOTADMINCLASSLIB:$(ROOT)%=%)

$(PROG)	:= LDFLAGS += -R$(OPENWINHOME)/lib:$(ADMINCLASSLIBDIR)

LDLIBS=		$(LIBTCL) $(LIBSSVR4) \
		$(LIBDB) $(LIBUTIL) $(LIBS_OW) $(LIBSADM) $(LDLIBS.cmd) \
		$(LIBINTL)

OTHERS=		$(LIBTCLDIR) $(LIBDBDIR) $(LIBUTILDIR)

.KEEP_STATE:

all: 		$(OTHERS) $(PROG) $(TXTS)

$(PROG):	$(OBJECTS)
	$(LINK.c) -o $@ $(OBJECTS) $(LDLIBS)
	$(POST_PROCESS)

install:	all

# During top down build libadmdb, libutil, etc may not be built yet -- 
# rather than require manual intervention, 
# go to each one and build it explicitly
$(OTHERS): FRC
	@cd $@; pwd; $(MAKE)

FRC:

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

include ../Makefile.targ
