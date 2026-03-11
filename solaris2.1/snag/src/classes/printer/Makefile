#
# @(#)Makefile	1.16	92/08/28 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#

# Define the class name
CLASS   =	printer
ACL	=	.acl
ACLLOCL	=	$(ACL)lock
MKMSGS	=	../../cmd/mkmsgs/mkmsgs
MSGMASTER =	msg_master
MSG	=	printer_msgs
TEXTDOMAIN =	$(MSG)
MSGOBJ	=	$(MSG).o
MSGLIB	=	lib$(MSG).so.1
MSGPO	=	$(TEXTDOMAIN).po


all:=		TARGET= all
install:=	TARGET= install
install_h:=	TARGET= install_h
install_meth:=	TARGET= install_meth
install_lib:=	TARGET= install_lib
install_disp:=	TARGET= install_disp
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

# Define the C-program method names as target variables (one per method)
RMPRINTER =	remove_printer
UNCONPRT =	unconfigure_printer
SERVSETUP =	setup_print_server
CLNTSETUP =	setup_print_client
LOCALSETUP =	setup_local_printer
CONFIGBSD =	configure_bsd_print_client
CONFIGS5 =	configure_s5_print_client
LISTPRT =	list_printers
LISTNPRT =	list_nis_printers
LISTDEV =	list_devices
VIEWPRT =	view_printer
MODPRT =	modify_printer
MODLOCPRT =	modify_local_printer
MODPRTCLT =	modify_print_client
DOLPSYSTEM = 	do_lpsystem
GETDEFPRT = 	get_default_printer

RCTOOL =	display.t \
		add.t \
		add_client.t \
		delete.t \
		find.t \
		main.t \
		method_params.t \
		modify.t \
		name_service.t \
		print_type.t \
		add_port.t \
		modify_port.t

RCUTIL =	misc_util.t \
		window_util.t \
		help_msgs_util.t

RC =		$(RCTOOL) $(RCUTIL)

# The display method for systems is written in TCL, as is the
# top-level admintool.  We let admintool really install it, so
# for systems we can just symlink to it.
ADMDISPLAY =	admintool.display
ADMDISPLAY_LINK = ../object/$(ADMDISPLAY)

ADMTELLABOUT =	admintool.tellabout
ADMTELLABOUT_LINK = ../object/$(ADMTELLABOUT)

HELP =		$(CLASS).info $(CLASS).hh

# Define miscellaneous text files to be installed in the class
ICONS =		printmgr.mask.icon printmgr.mono.icon printmgr32.mono.icon
SMALLICON =	.printer.icon
TXTS =		$(RCTOOL) .info.text $(ICONS) $(SMALLICON) $(MSGMASTER)
TXTLINKS =	$(RCUTIL)

#Define the object files for each C-program method to be built
ADDPRINTEROBJ =	addprinter.o
RMPRINTEROBJ =	remove_printer.o entry.o check_lp_daemons.o
UNCONPRTOBJ =	unconfigure_printer.o do_system.o printer_utils.o
SERVSETUPOBJ =	setup_print_server.o addtable.o entry.o nis_printer_utils.o check_lp_daemons.o
CLNTSETUPOBJ =	setup_print_client.o check_lp_daemons.o
LOCALSETUPOBJ =	setup_local_printer.o do_system.o do_filters.o \
		printer_utils.o setup_network_access.o
CONFIGBSDOBJ =	configure_bsd_print_client.o do_system.o \
		setup_network_access.o printer_utils.o \
		do_filters.o
CONFIGS5OBJ =	configure_s5_print_client.o do_system.o \
		setup_network_access.o do_filters.o printer_utils.o
LISTPRTOBJ =	list_printers.o check_lp_daemons.o
LISTNPRTOBJ =	list_nis_printers.o check_lp_daemons.o
LISTDEVOBJ =	list_devices.o check_lp_daemons.o
VIEWPRTOBJ =	view_printer.o printer_utils.o entry.o check_lp_daemons.o
MODPRTOBJ =	modify_printer.o nis_printer_utils.o entry.o addtable.o check_lp_daemons.o
MODLOCPRTOBJ =	modify_local_printer.o do_system.o printer_utils.o
MODPRTCLTOBJ =	modify_print_client.o do_system.o printer_utils.o
DOLPSYSTEMOBJ = do_lpsystem.o do_system.o
GETDEFPRTOBJ = 	get_default_printer.o do_system.o check_lp_daemons.o


# Define the set of C-program methods to be made (list of method targets)
PROGS =		$(ADDPRINTER) $(RMPRINTER) $(SERVSETUP) \
		$(LOCALSETUP) $(CONFIGBSD) $(CONFIGS5) \
		$(CLNTSETUP) $(LISTPRT) $(UNCONPRT) $(VIEWPRT) \
		$(DOLPSYSTEM) $(MODPRT) $(MODLOCPRT) $(MODPRTCLT) \
		$(LISTDEV) $(LISTNPRT) $(GETDEFPRT)

# Define the set of C-program object files created by this Makefile
OBJECTS =	$(ADDPRINTEROBJ) $(RMPRINTEROBJ) \
		$(SERVSETUPOBJ) $(LOCALSETUPOBJ) $(CONFIGBSDOBJ) \
		$(CONFIGS5OBJ) $(CLNTSETUPOBJ) $(LISTPRTOBJ) \
		$(UNCONPRTOBJ) $(VIEWPRTOBJ) $(DOLPSYSTEMOBJ) \
		$(MODPRTOBJ) $(MODLOCPRTOBJ) $(MODPRTCLTOBJ) \
		$(GETDEFPRTOBJ)

# Define the set of C-program source files used by this Makefile
SRCS =		$(OBJECTS:.o=.c)

SRCMSGS =	$(MSG).c $(MSG).h $(MSGPO)

# Define the set of files to be cleaned up by this Makefile
CLOBBERFILES =	$(MSGPO) $(PROGS) $(ACLLOCK) *%

# Define the exported headers for this class
EXPHDRS =	cl_printer_parms.h cl_printer_errs.h

include ../Makefile.classes

# Following variables define where to find header files
LOCINC   =	.
RELINC  =	../lib
GENINC  =
CPPFLAGS =	$(LOCINC:%=-I%) $(RELINC:%=-I%) $(GENINC:%=-I%) \
		$(CPPFLAGS.master)

# link time search for private libraries first in local build tree to get 
# "latest" version, then in normal location to get "previous" version
LIBADMAPM =	-ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc
LIBADMUTIL =	-L../lib -L$(ROOTADMINCLASSLIBDIR) -ladmutil -lsocket -lnsl -lgen
LIBSOCKET = 	-lsocket -lnsl
LIBELF =	-lelf
LIBINTL =	-lintl
LIBMSGS =	-L. -L$(ROOTADMINCLASSLIBDIR) -l$(MSG)
LIBRARIES =	$(MSGLIB)
ROOTADMINCLASSLIBS=	$(LIBRARIES:%=$(ROOTADMINCLASSLIBDIR)/%)

# conditional assignments
pics/%.o  :=	CPPFLAGS.master += -K PIC

# build rule for "portable" source
objs/%.o profs/%.o pics/%.o: %.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

# Definition of full path target definitions (based on Makefile.class)
ROOTUSRINCL =		$(ROOT)/usr/include/admin
ROOTUSRINCLEXP=		$(EXPHDRS:%=$(ROOTUSRINCL)/%)
ROOTADMINCLASSDIR =	$(ROOTADMINCLASS)/$(CLASS)
ROOTADMINCLASSPROGS =	$(PROGS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSSCRIPTS =	$(SCRIPTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTXTS =	$(TXTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTXTLINKS = $(TXTLINKS:%=$(ROOTADMINCLASSDIR)/%)
ROOTCLASSACL 	=	$(ACL:%=$(ROOTADMINCLASSDIR)/%)
ROOTCLASSACLLOCK =	$(ACLLOCK:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSDISPLAY =	$(ADMDISPLAY:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTELLABOUT = $(ADMTELLABOUT:%=$(ROOTADMINCLASSDIR)/%)

ROOTADMINHELPDIR =	$(ROOTADMINCLASS)/locale/C/help
ROOTADMINHELPINFO =	$(HELP:%=$(ROOTADMINHELPDIR)/%)

# Following defines protections under which methods should be installed.
$(ROOTUSRINCLEXP) 	:=	FILEMODE = 644
$(ROOTADMINCLASSPROGS)	:=	FILEMODE = 0711
$(ROOTADMINCLASSSCRIPTS) :=	FILEMODE = 0755
$(ROOTADMINCLASSTXTS)	:=	FILEMODE = 0644
$(ROOTADMINHELPINFO)	:=	FILEMODE = 0644
$(ROOTCLASSACL)		:=	FILEMODE = 0644
$(ROOTCLASSACLLOCK)	:=	FILEMODE = 0644
$(ROOTADMINCLASSDISPLAY) :=	FILEMODE = 0711
$(ROOTADMINCLASSLIBS)   :=	FILEMODE = 0644

$(ROOTADMINCLASSDIR) :=	DIRMODE = 711
$(ROOTADMINCLASSLIBDIR)	:=	DIRMODE = 0711

# Conditional redefinition of objects based upon method
$(ADDPRINTER)		:=	OBJS =	$(ADDPRINTEROBJ)
$(RMPRINTER)		:=	OBJS =	$(RMPRINTEROBJ)
$(UNCONPRT)		:=	OBJS =	$(UNCONPRTOBJ)
$(SERVSETUP)		:=	OBJS =	$(SERVSETUPOBJ)
$(CLNTSETUP)		:=	OBJS =	$(CLNTSETUPOBJ)
$(LOCALSETUP)		:=	OBJS =	$(LOCALSETUPOBJ)
$(CONFIGBSD)		:=	OBJS =	$(CONFIGBSDOBJ)
$(CONFIGS5)		:=	OBJS =	$(CONFIGS5OBJ)
$(LISTPRT)		:=	OBJS =	$(LISTPRTOBJ)
$(LISTNPRT)		:=	OBJS =	$(LISTNPRTOBJ)
$(LISTDEV)		:=	OBJS =	$(LISTDEVOBJ)
$(VIEWPRT)		:=	OBJS =	$(VIEWPRTOBJ)
$(MODPRT)		:=	OBJS =	$(MODPRTOBJ)
$(MODLOCPRT)		:=	OBJS =	$(MODLOCPRTOBJ)
$(MODPRTCLT)		:=	OBJS =	$(MODPRTCLTOBJ)
$(DOLPSYSTEM)		:=	OBJS =	$(DOLPSYSTEMOBJ)
$(GETDEFPRT)		:=	OBJS =	$(GETDEFPRTOBJ)


# Conditional redefinition of libraries based upon method
$(ADDPRINTER)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(RMPRINTER)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(UNCONPRT)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(SERVSETUP)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(CLNTSETUP)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(LOCALSETUP)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(CONFIGBSD)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(CONFIGS5)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(LISTPRT)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(LISTNPRT)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(LISTDEV)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(VIEWPRT)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(MODPRT)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(MODLOCPRT)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(MODPRTCLT)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(DOLPSYSTEM)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(GETDEFPRT)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)


# Unconditional addition of LD_RUN_PATH to link of all methods to force
# run time search for libraries to pick up "standard" version even if
# LD_LIBRARY_PATH isn't set
$(PROGS)		:= LDFLAGS += -R$(ROOTADMINCLASSLIBDIR:$(ROOT)%=%)

# Installation of links and normal programs must be handled by different
# install rules.  These are covered by the following conditionals.
$(TXTLINKS)	:= INS.file = $(RM) $@; $(SYMLINK) ../object/$@ $@
$(ROOTADMINCLASSTXTLINKS)	:= INS.file = $(RM) $@; $(SYMLINK) ../object/$< $@

$(ROOTADMINCLASSDISPLAY)	:= INS.file = $(RM) $(ROOTADMINCLASSDISPLAY); $(SYMLINK) $(ADMDISPLAY_LINK) $(ROOTADMINCLASSDISPLAY)
$(ROOTADMINCLASSTELLABOUT)	:= INS.file = $(RM) $(ROOTADMINCLASSTELLABOUT); $(SYMLINK) $(ADMTELLABOUT_LINK) $(ROOTADMINCLASSTELLABOUT)

LDLIBS +=       $(LIBS) $(LIBINTL) $(LIBMSGS)

# No changes required below this line for adding new methods
.KEEP_STATE:

all: 		$(PROGS) $(ACLLOCK) $(ADMDISPLAY) $(TXTS) $(TXTLINKS)

meth:		$(PROGS)

$(ACLLOCK):
		$(TOUCH) $@

FRC:

$(PROGS):       $$(OBJS) $(LIBRARIES)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)
 
$(OBJECTS):	$(SRCMSGS)


$(MSGLIB):	pics $(MSGOBJ)
	$(LD) -G -z text -h $(MSGLIB) -o $@ $(MSGOBJ)
	BASENAME=`expr $@ : '\(.*\)\.'`; $(RM) $$BASENAME; $(SYMLINK) ./$@ $$BASENAME

objs profs pics libp:
	-@mkdir $@

# build xxx_message.o file for inclusion in links of individual methods
$(MSGOBJ):	$(SRCMSGS)

# build xxx_message.c and xxx_message.h files
$(SRCMSGS):	$(MKMSGS) $(MSGMASTER)
#	also build the xxx_message.po file that will be used as input to the
#	localization process -- not sure where to put it or how to distribute it
		$(MKMSGS) -d $(TEXTDOMAIN) < $(MSGMASTER)

# build the tool that processes msg files if it isn't built already
$(MKMSGS):	$(MKMSGS).c
		?$(CC) -o $(MKMSGS) $(MKMSGS).c

# include "install_h" as a dependency of next target if our interfaces are published
install:        all \
		install_meth \
		install_lib \
		install_disp \
		$(ROOTCLASSACL) \
		$(ROOTCLASSACLLOCK)
 
install_h:      $(ROOTUSRINCLEXP)
 
install_meth:   $(ROOTADMINCLASSDIR) $(ROOTADMINCLASSPROGS) \
		$(ROOTADMINCLASSSCRIPTS) $(ROOTADMINCLASSLINKS)

install_lib:	$(ROOTADMINCLASSLIBDIR) $(ROOTADMINCLASSLIBS)

install_disp:	$(ROOTADMINCLASSTXTS) $(ROOTADMINCLASSTXTLINKS) \
		$(ROOTADMINCLASSDISPLAY) $(ROOTADMINCLASSTELLABOUT) \
		$(ROOTADMINHELPINFO)

$(ROOTUSRINCL)/%: %
	$(INS.file)
 
$(ROOTADMINCLASS)/$(CLASS)/%: %
	$(INS.file)
 
$(ROOTADMINCLASSDIR):
	$(INS.dir)
 
$(ROOTADMINCLASSLIBDIR):
	$(INS.dir)

$(ROOTADMINCLASSLIBDIR)/%: %
	$(INS.file)
	BASENAME=`expr $@ : '\(.*\)\.'`; $(RM) $$BASENAME; $(SYMLINK) ./$< $$BASENAME

$(ROOTADMINHELPDIR)/%: %
	$(INS.file)
 
$(ADMDISPLAY):  FRC

$(ADMTELLABOUT):  FRC

$(TXTLINKS):
	$(INS.file)

lint:           lint_SRCS
 
clean:
	$(RM) $(OBJECTS) $(MSGOBJ) $(LIBRARIES)
 
include ../Makefile.targ
 
FRC:

