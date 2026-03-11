#
# @(#)Makefile	1.117 20 Jul 1992 Copyright 1989-1991 Sun Microsystems, Inc.
#

all:	

ROOTPATH=../
include $(ROOTPATH)Makefile.master

SUNOS_CPS	=	$(DESTDIR)/bin/cps
SVR4_CPS	=	$(OPENWINHOME)/bin/cps
JLE_CPS		=	$(SUNDAEHOME)/bin/cps
CPS		=	$($(TARG_SYS)_CPS)

TAGS		=	/vol/gnu/bin/sun4/etags

SUNOS_INSTALL	=	/usr/bin/install
SVR4_INSTALL	=	/usr/ucb/install
INSTALL		=	$($(TARG_SYS)_INSTALL)

SVR4_XGETTEXT_OPTS		= -n -c STRING_EXTRACTION
SUNOS_XGETTEXT_OPTS		= -d -n -c STRING_EXTRACTION
JLE_XGETTEXT_OPTS		= -d -n -c STRING_EXTRACTION
XFP_XGETTEXT_OPTS		= $(JLE_XGETTEXT_OPTS)
XGETTEXT_OPTS			= $($(TARG_SYS)_XGETTEXT_OPTS)

SUNOS_XGETTEXT_SINGLE_DOMAIN	= -o
JLE_XGETTEXT_SINGLE_DOMAIN	= -o
SVR4_XGETTEXT_SINGLE_DOMAIN	= -d
XFP_XGETTEXT_SINGLE_DOMAIN	= $(JLE_XGETTEXT_SINGLE_DOMAIN)
XGETTEXT_SINGLE_DOMAIN		= $($(TARG_SYS)_XGETTEXT_SINGLE_DOMAIN)

XGETTEXT	= $($(TARG_SYS)_XGETTEXT_PATH)/xgettext

SUNOS_INCLPATH	=	-I../include -I$(DESTDIR)/include
SVR4_INCLPATH	=	-I../include/SVR4 -I../include -I$(OPENWINHOME)/include
JLE_INCLPATH	=	-I../include \
			-I$(DESTDIR)/include \
			-I$(SUNDAEHOME)include
INCLPATH	=	$($(TARG_SYS)_INCLPATH)
TAGS_FILE	=	TAGS

LIBHELPDIR	=	$(PRODLIBDIR)/help

#DEBUG		=	-DDEBUG
#LOG		=	-DLOG
OPTIM		=	$(DBX)

SUNOS_DEFINES	=	$(DEBUG) $(LOG)
SVR4_DEFINES	=	$(DEBUG) -DSVR4 -DSYSV
JLE_DEFINES	=	$(DEBUG) $(LOG)
DEFINES		=	$($(TARG_SYS)_DEFINES)

DVLIBDIR	=	../lib
CCFLAGS		+=	$(OPTIM) $(DEFINES) $(INCLPATH) $(OPTIONS)
CPSFLAGS	+=	$(DEFINES) -s0

SUNOS_LIBPATH	=	-L$(DVLIBDIR) -L$(DESTDIR)/lib
SVR4_LIBPATH	=	-L$(DVLIBDIR) -L$(OPENWINHOME)/lib
JLE_LIBPATH	=	-L$(DVLIBDIR) -L$(DESTDIR)/lib -L$(SUNDAEHOME)/lib
LIBPATH		=	$($(TARG_SYS)_LIBPATH)

LIBDV		=	../lib/libdv.a
INFOFILES	=	helpviewer.info viewer.info

SUNOS_DVLIBS	=	-ldv -ldeskset -lxvps -lcps -lxview -lolgx	\
			-lX11 -lrpcsvc
SVR4_DVLIBS	=	-ldv -lintl -ldl -ldeskset -ltt -lxvps -lcps 	\
			-lxview	-lolgx -lX11 -lrpcsvc -lnsl -lsocket
JLE_DVLIBS	=	-ldv -lxvps -lcps -lxview -lolgx \
			-lmltext -lxim -lX11 -ldeskset \
			-lrpcsvc -lmle
DVLIBS		=	$($(TARG_SYS)_DVLIBS)

# added this
LIBPATH		+=	$(XPG2_LIB_DIR)
DVLIBS		+=	$(XPG2_LIBRARY) -lm

HDRS		=	common.h	\
			docfinder.h	\
			docinfo.h	\
			gen_link.h	\
			hist_stack.h	\
			psio.h		\
			psviewer.h	\
			rpc_mgr.h	\
			spothelp.h	\
			viewer.h	\
			viewmgr.h	\
			xvcanvas.h	\
			xvframe.h	\
			xvpanel.h	\
			xvscrollbar.h	\
			xvsubwin.h

C++FILES	=	docfinder.cc	\
			docinfo.cc	\
			gen_link.cc	\
			hist_stack.cc	\
			main.cc		\
			psviewer.cc	\
			rpc_mgr.cc	\
			utils.cc	\
			viewmgr.cc	\
			xvcanvas.cc	\
			xvframe.cc	\
			xvpanel.cc	\
			xvscrollbar.cc	\
			xvsubwin.cc	

CPSFILES	=	cps_iface.cps

C++OBJS		=	$(C++FILES:%.cc=%.o)
COBJS		=	$(CFILES:%.c=%.o)
OBJS		=	$(C++OBJS) $(COBJS)
SRCS		=	$(C++FILES) $(CFILES) $(CPSFILES)

DOCVIEWER	=	docviewer
HELPVIEWER	=	helpviewer
EXECS		=	$(DOCVIEWER) $(HELPVIEWER)
MSG_CATALOGS	=	$(EXECS:%=%.po)

#
# The current version
#
VERSION		= "1.1"

#
# runld.sh links libC.a (the C++ library) statically with these binaries
#
RUNLD		=	../runld.sh
#
# runld.sh needs to know where the C++ directory is
#
RUNLD_C++DIR	=	$(CCC:%/CC=%)

#
# Tell make to keep track of dependencies automatically
#
.KEEP_STATE:

all:		$(EXECS)

.INIT:		$(HDRS)

$(DOCVIEWER):	$(RUNLD) $(OBJS) incrVers.sh $(LIBDV) $(LIBXVPS)
		@echo "Updating version.cc ... "
		@sh incrVers.sh $(VERSION)
		$(CCC) $(CCFLAGS) -c version.cc
		sh $(RUNLD) $(RUNLD_C++DIR) $@  $(LDFLAGS) -- \
			version.o $(OBJS) $(LIBPATH) $(DVLIBS)
		@echo ""
		@echo "Compilation finished at `date`"

$(HELPVIEWER):	$(DOCVIEWER)
		rm -f $(HELPVIEWER)
		ln $(DOCVIEWER) $(HELPVIEWER)
		@echo ""
		@echo "$(HELPVIEWER) created at `date`"

#
# For some reason, CPS files don't build properly the first time
# without explicitly declaring the dependencies
#
xvcanvas.o:	cps_iface.h
cps_iface.h:	cps_iface.cps

#
# Create the message catalogs
#
$(DOCVIEWER).po: $(C++FILES) $(HDRS)
	$(XGETTEXT) $(XGETTEXT_SINGLE_DOMAIN) $(DOCVIEWER) \
			$(XGETTEXT_OPTS) $(C++FILES) $(HDRS)

$(HELPVIEWER).po: $(C++FILES) $(HDRS)
	$(XGETTEXT) $(XGETTEXT_SINGLE_DOMAIN) $(HELPVIEWER) \
			$(XGETTEXT_OPTS) $(C++FILES) $(HDRS)

#
# This target will create the tags file
#
$(TAGS_FILE):	$(C++FILES) $(HDRS) $(CPSFILES:%.cps=%.h)
	$(TAGS) -f $(TAGS_FILE) $(C++FILES) $(HDRS) $(CPSFILES:%.cps=%.h)

#
# This target will install the binary in $(PRODBINDIR) and the
# *.info files in $(LIBHELPDIR)
#
install:	$(EXECS) $(INFOFILES) $(MSG_CATALOGS)
		$(INSTALL) -s -o bin -g bin -m 755 $(DOCVIEWER) $(PRODBINDIR)
		cd $(PRODBINDIR); rm -f $(HELPVIEWER); \
			ln -s ./$(DOCVIEWER) $(HELPVIEWER)
		$(INSTALL) -d -o bin -g bin -m 755 $(LIBHELPDIR)
		$(INSTALL) -o bin -g bin -m 644 $(INFOFILES) $(LIBHELPDIR)
		$(INSTALL) -o bin -g bin -m 644 $(MSG_CATALOGS) ../$(MSG_PATH)
clean:
		rm -f $(OBJS) cps_iface.h version.cc cps_iface.h.BAK \
			$(EXECS) core $(EXECS) $(BCOPY)

really_clean:
		sccs clean
		rm -f $(OBJS) cps_iface.h $(SRCS) $(HDRS) core *.BAK *~

list:
		@echo $(SRCS) $(HDRS)
