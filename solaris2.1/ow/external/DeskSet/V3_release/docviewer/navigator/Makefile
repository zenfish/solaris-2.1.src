#
# @(#)Makefile	1.116 21 Oct 1992 Copyright 1989-1991 Sun Microsystems, Inc.
#

PROG		= 	navigator

all:

ROOTPATH=../
include $(ROOTPATH)Makefile.master


#DEBUG		=	-DDEBUG
#LOG		=	-DLOG
SUNOS_INCLPATH	=	-I../include -I$(DESTDIR)/include 
SVR4_INCLPATH	=	-I../include/SVR4 -I../include -I$(OPENWINHOME)/include
SUNOS_INSTALL	=	/usr/bin/install
SVR4_INSTALL	=	/usr/ucb/install
INSTALL		=	$($(TARG_SYS)_INSTALL)
INCLPATH	+=	$($(TARG_SYS)_INCLPATH)
SUNOS_DEFINES	=	$(DEBUG) $(LOG)
SVR4_DEFINES	=	$(DEBUG) -DSVR4 -DSYSV
DEFINES		+=	$($(TARG_SYS)_DEFINES)
CCFLAGS		+=	$(OPTIM) $(DEFINES) $(INCLPATH)
CFLAGS		=	$(OPTIM) $(DEFINES) $(INCLPATH)
SUNOS_LIBPATH	=	-L$(DESTDIR)/lib -L../lib
SVR4_LIBPATH	=	-L$(OPENWINHOME)/lib -L../lib
LIBPATH		=	$($(TARG_SYS)_LIBPATH)
SUNOS_NAVLIBS	=	-lft -ldv -ldeskset -lxview -lolgx -lX11 -lm
SVR4_NAVLIBS	=	-lft -ldv -ldeskset -ltt -lintl -ldl -lxview -lolgx -lX11 -lrpcsvc -lnsl -lsocket -lm
NAVLIBS		=	$($(TARG_SYS)_NAVLIBS)
LIBHELPDIR	=	$(PRODLIBDIR)/help

SVR4_XGETTEXT_OPTS	= -c STRING_EXTRACTION
SUNOS_XGETTEXT_OPTS	= -d -n -c STRING_EXTRACTION
JLE_XGETTEXT_OPTS	= -d -n -c STRING_EXTRACTION
XFP_XGETTEXT_OPTS	= $(JLE_XGETTEXT_OPTS)

SUNOS_XGETTEXT_SINGLE_DOMAIN	= -o
JLE_XGETTEXT_SINGLE_DOMAIN	= -o
SVR4_XGETTEXT_SINGLE_DOMAIN	= -d
XFP_XGETTEXT_SINGLE_DOMAIN	= $(JLE_XGETTEXT_SINGLE_DOMAIN)
XGETTEXT_SINGLE_DOMAIN		= $($(TARG_SYS)_XGETTEXT_SINGLE_DOMAIN)

XGETTEXT	=	$($(TARG_SYS)_XGETTEXT_PATH)/xgettext

TEXTDOMAIN	=	$(PROG)

XGETTEXT_OPTS	= $($(TARG_SYS)_XGETTEXT_OPTS) $(XGETTEXT_SINGLE_DOMAIN)

MSG_CATALOGS	=	$(PROG:%=%.po)

#
# Version label that appears in the Navigator frame header
# i.e., ("Navigator $VERSION")
#
DATE		=	`date +'%h %d 19%y'`
#VERSION	=	1.1 Beta \($(DATE)\)
VERSION		=	1.1

SOURCES		=	$(SOURCES.c)	\
			$(SOURCES.cc)

OBJECTS 	=	$(SOURCES.c:%.c=%.o)	\
			$(SOURCES.cc:%.cc=%.o)

SOURCES.cc	=	bookmark.cc	\
			bookmarkedit.cc	\
			bookmarklist.cc	\
			bookmarkmgr.cc	\
			doclist.cc	\
			hitlist.cc	\
			inputwin.cc	\
			main.cc		\
			modemgr.cc	\
			printwin.cc	\
			propsheet.cc	\
			query.cc	\
			queryhist.cc	\
			queryprops.cc	\
			searchctrl.cc	\
			searchdoc.cc	\
			searcher.cc	\
			searchmgr.cc	\
			tochier.cc	\
			toclist.cc	\
			tocmgr.cc	\
			winctrl.cc	\
			winframe.cc	\
			winlist.cc	\
			winmgr.cc	\
			xview.cc

SOURCES.c	=	


#
# runld.sh links libC.a (the C++ library) statically with these binaries
#
RUNLD		=	../runld.sh
#
# runld.sh needs to know where the C++ directory is
#
RUNLD_C++DIR	=	$(CCC:%/CC=%)


HFILES_SCCS:sh	=	echo SCCS/s.*.h
HFILES		=	$(HFILES_SCCS:SCCS/s.%=%)

.INIT:		$(HFILES)

.KEEP_STATE:

all:		$(PROG)

INFOFILES	=	navigator.info

#
# This target will install the binary in $(PRODBINDIR) and the
# *.info files in $(LIBHELPDIR)
#
install:	$(PROG) $(INFOFILES) $(MSG_CATALOGS)
		$(INSTALL) -s -o bin -g bin -m 755 $(PROG) $(PRODBINDIR)
		$(INSTALL) -d -o bin -g bin -m 755 $(LIBHELPDIR)
		$(INSTALL) -o bin -g bin -m 644 $(INFOFILES) $(LIBHELPDIR)
		$(INSTALL) -o bin -g bin -m 644 $(MSG_CATALOGS) ../$(MSG_PATH)

$(PROG):	$(RUNLD) $(OBJECTS) 
		@echo char \*navigator_version = \"$(VERSION)\"\; > version.cc
		$(CCC) $(CCFLAGS) -c version.cc
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			version.o $(OBJECTS) $(LIBPATH) $(NAVLIBS)
		@echo "Compile finished at `date`"

$(PROG).po:	$(SOURCES) $(HFILES)
		-? $(CCC) $(DEFINES) $(INCLPATH) -E \
		$(SOURCES) | \
		$(XGETTEXT) $(XGETTEXT_OPTS) $(TEXTDOMAIN) - 

clean:
		rm -f $(OBJECTS) $(PROG) $(MSG_CATALOGS) version.cc version.o
