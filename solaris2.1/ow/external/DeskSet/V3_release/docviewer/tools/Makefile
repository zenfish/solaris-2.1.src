#
# @(#)Makefile	1.81 92/07/20 Copyright 1990-1991 Sun Microsystems, Inc.
#

all:

ROOTPATH=../
include $(ROOTPATH)Makefile.master

#
# explicitly set lex and yacc
#
SUNOS_LEX	=	$(CCC:%/CC=%)/lex++
#SVR4_LEX	=	$(CCC:%/CC=%)/lex
SVR4_LEX	=	/usr/ccs/bin/lex
JLE_LEX		=	lex
LEX		=	$($(TARG_SYS)_LEX)

SUNOS_YACC	=	$(CCC:%/CC=%)/yacc++
#SVR4_YACC	=	$(CCC:%/CC=%)/yacc
SVR4_YACC	=	/usr/ccs/bin/yacc
JLE_YACC	=	yacc
YACC		=	$($(TARG_SYS)_YACC)

SVR4_XGETTEXT_OPTS	= -n -c STRING_EXTRACTION
SUNOS_XGETTEXT_OPTS	= -d -n -c STRING_EXTRACTION
JLE_XGETTEXT_OPTS	= -d -n -c STRING_EXTRACTION
XFP_XGETTEXT_OPTS	= $(JLE_XGETTEXT_OPTS)
XGETTEXT_OPTS		= $($(TARG_SYS)_XGETTEXT_OPTS)

SUNOS_XGETTEXT_SINGLE_DOMAIN	= -o
JLE_XGETTEXT_SINGLE_DOMAIN	= -o
SVR4_XGETTEXT_SINGLE_DOMAIN	= -d
XFP_XGETTEXT_SINGLE_DOMAIN	= $(JLE_XGETTEXT_SINGLE_DOMAIN)
XGETTEXT_SINGLE_DOMAIN		= $($(TARG_SYS)_XGETTEXT_SINGLE_DOMAIN)

XGETTEXT	= $($(TARG_SYS)_XGETTEXT_PATH)/xgettext

#DEBUG		=	-DDEBUG

SUNOS_INSTALL	=	/usr/bin/install
SVR4_INSTALL	=	/usr/ucb/install
INSTALL		=	$($(TARG_SYS)_INSTALL)

SUNOS_DEFINES	=	$(DEBUG)
SVR4_DEFINES	=	$(DEBUG) -DSVR4 -DSYSV
JLE_DEFINES	=	$(DEBUG)
DEFINES		=	$($(TARG_SYS)_DEFINES)

SUNOS_INCLPATH	=	-I../include -I$(OPENWINHOME)/include
SVR4_INCLPATH	=	-I../include/SVR4 -I../include -I$(OPENWINHOME)/include
JLE_INCLPATH	=	-I../include \
			-I$(DESTDIR)/include \
			-I$(SUNDAEHOME)include
INCLPATH	=	$($(TARG_SYS)_INCLPATH)

CCFLAGS		+=	$(OPTIM) $(DEFINES) $(INCLPATH)
CFLAGS		+=	$(OPTIM) $(DEFINES) $(INCLPATH)

DVLIBPATH	=	-L../lib
FTLIBPATH	=	-L../lib
FTLIB		=	$(FTLIBPATH) -lft

SUNOS_DVLIB	=	$(DVLIBPATH) -ldv -lrpcsvc -lI18N
SVR4_DVLIB	=	$(DVLIBPATH) -ldv -lintl -lrpcsvc -lnsl -lsocket
JLE_DVLIB	=	$(DVLIBPATH) -ldv -lrpcsvc
DVLIB		=	$($(TARG_SYS)_DVLIB) -lm

SUNOS_OWLIBPATH	=	-L$(OPENWINHOME)/lib
SVR4_OWLIBPATH	=	-L$(OPENWINHOME)/lib
JLE_OWLIBPATH	=	-L$(DESTDIR)/lib -L$(SUNDAEHOME)/lib
OWLIBPATH	=	$($(TARG_SYS)_OWLIBPATH)

SUNOS_OWLIB	= 	$(OWLIBPATH) -lxview -lolgx -lX11
SVR4_OWLIB	= 	$(OWLIBPATH) -lxview -lolgx -lX11
JLE_OWLIB 	=	$(OWLIBPATH) -lxview -lolgx -lmltext -lxim -lX11 -lmle
OWLIB		=	$($(TARG_SYS)_OWLIB)

TOOLS		=	abcheck		\
			bookcheck	\
			bookcopy	\
			bookdump	\
			bookgen		\
			bookinfo	\
			docinfo		\
			dvwhere		\
			idlookup	\
			rangecheck

VIEWOPEN	=	viewopen
HELPOPEN	=	helpopen

BINS		=	bookinfo	\
			$(VIEWOPEN)	\
			viewprint

SCRIPTS		=	mkbookinfo


TOOLSDIR	=	$(PRODBINDIR:%/bin=%)/tools

MSG_CATALOGS	=	$(BINS:%=%.po)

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

all:		$(BINS) $(TOOLS)

bookcheck:	bookcheck.o $(RUNLD)
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			bookcheck.o $(DVLIB)

bookcopy:	bookcopy.o $(RUNLD)
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			bookcopy.o $(DVLIB)

bookdump:	bookdump.o $(RUNLD)
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			bookdump.o $(DVLIB)

bookgen:	bookgen.o tocyacc.o tocfile.o $(RUNLD)
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			bookgen.o tocyacc.o tocfile.o $(DVLIB)

bookinfo:	bookinfo.o $(RUNLD)
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			bookinfo.o $(FTLIB) $(DVLIB)

docinfo:	docinfo.o $(RUNLD)
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			docinfo.o $(DVLIB)

viewman:	viewman.o $(RUNLD)
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			viewman.o $(DVLIB)

viewopen:	viewopen.o $(RUNLD)
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			viewopen.o $(OWLIB) $(DVLIB)

viewprint:	viewprint.o toklst.o $(RUNLD)
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			viewprint.o toklst.o $(DVLIB)

dvwhere:	dvwhere.o $(RUNLD)
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			dvwhere.o $(OWLIB) $(DVLIB)

$(HELPOPEN):	$(VIEWOPEN)
		rm -f $(HELPOPEN); ln -s ./$(VIEWOPEN) $(HELOPEN)

idlookup:	idlookup.o idtab.o $(RUNLD)
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			idlookup.o idtab.o $(DVLIB)

rangecheck:	rangecheck.o $(RUNLD)
		sh $(RUNLD) $(RUNLD_C++DIR) $@ $(LDFLAGS) -- \
			rangecheck.o $(DVLIB)

#
# Should generate 'toclex.c' from 'toclex.l', but there's a bug
# in lex++ that makes 'make's default lex rule (lex -t foo.l > foo.c)
# not work.
#
tocyacc.o:	lex.yy.c y.tab.c
		$(CCC) $(CCFLAGS) -c -o tocyacc.o y.tab.c

y.tab.c:	tocyacc.y
		$(YACC) tocyacc.y

lex.yy.c:	toclex.l
		$(LEX) toclex.l

viewprint.o:	viewprint.cc
		$(CCC) $(CCFLAGS) -I. -c viewprint.cc

toklst.o:	toklst.cc
		$(CCC) $(CCFLAGS) -I. -c toklst.cc

bookinfo.po:	bookinfo.cc
		$(XGETTEXT) $(XGETTEXT_SINGLE_DOMAIN) bookinfo \
			$(XGETTEXT_OPTS) bookinfo.cc

viewopen.po:	viewopen.cc
		$(XGETTEXT) $(XGETTEXT_SINGLE_DOMAIN) viewopen \
			$(XGETTEXT_OPTS) viewopen.cc

viewprint.po:	viewprint.cc toklst.cc
		$(XGETTEXT) $(XGETTEXT_SINGLE_DOMAIN) viewprint \
			$(XGETTEXT_OPTS) viewprint.cc toklst.cc

install:	$(BINS) $(SCRIPTS) $(MSG_CATALOGS)
		$(INSTALL) -s -o bin -g bin -m 755 $(BINS) $(PRODBINDIR)
		$(INSTALL) -o bin -g bin -m 755 $(SCRIPTS) $(PRODBINDIR)
		cd $(PRODBINDIR); rm -f $(HELPOPEN); \
			ln -s ./$(VIEWOPEN) $(HELPOPEN)
		$(INSTALL) -o bin -g bin -m 644 $(MSG_CATALOGS) ../$(MSG_PATH)

install_tools:	$(TOOLS)
		$(INSTALL) -d -o bin -g bin -m 755 $(TOOLSDIR)
		$(INSTALL) -o bin -g bin -m 755 $(TOOLS) $(TOOLSDIR)

clean:
		rm -f *.o lex.yy.c $(MSG_CATALOGS)
