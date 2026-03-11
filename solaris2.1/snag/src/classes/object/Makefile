#
# @(#)Makefile 1.28 92/08/27 SMI
#
# Copyright (c) 1991, 1992 by Sun Microsystems, Inc.
#

# Define the class name
CLASS = 	object
ACL	=	.acl
ACLLOCK	=	$(ACL)lock

# Define the C-program method names as target variables (one per method)
# LIST_CLASS =		listclass
# WHERE_AM_I =		where_am_i
LIST_CLASS_PATH =	listclasspath
COMMENT_WINDOW =	comment.display
ADMDISPLAY =		admintool.display
ADMTELLABOUT =		admintool.tellabout
HELP =			admintool.info admintool.hh
ICONS =			admintool.mask.icon admintool.mono.icon .default.icon

# Define the TCL scripts for Admintool
TCLTOOL =	display.t \
		main.t 
# Define the TCL scripts that can be shared by all TCL tools
TCLUTIL =	misc_util.t \
		window_util.t \
		help_msgs_util.t
# Define all the TCL scripts we want to install
TCL =		$(TCLTOOL) $(TCLUTIL)

# Define the shell script method names to be installed in the class
SCRIPTS =

# Define miscellaneous text files to be installed in the class
TXTS =			$(HELP)

# Define the object files for each C-program method to be built
# LIST_CLASS_OBJ =	listclass.o
# WHERE_AM_I_OBJ =	where_am_i.o
LIST_CLASS_PATH_OBJ =	listclasspath.o
COMMENT_WINDOW_OBJ =	comment_ui.o comment_stubs.o
ADMTELLABOUT_OBJ =	admintool.tellabout.o

# Define the set of C-program methods to be made (list of method targets)
PROGS =		$(LIST_CLASS_PATH) $(COMMENT_WINDOW) $(ADMTELLABOUT)

# Define the set of C-program object files created by this Makefile
OBJECTS =	$(LIST_CLASS_PATH_OBJ) $(COMMENT_WINDOW_OBJ) $(ADMTELLABOUT_OBJ)

# Define the set of C-program source files used by this Makefile
SRCS =		$(OBJECTS:.o=.c)

# Define the set of files to be cleaned up by this Makefile
CLOBBERFILES =	$(PROGS) $(ACLLOCK) $(ADMDISPLAY) $(ADMTELLABOUT) *%

include ../Makefile.classes

# Following variables define where to find header files
LOCINC =	.
RELINC =	
GENINC =	$(OPENWINHOME)/include
CPPFLAGS =	 -DSVR4 $(LOCINC:%=-I%) $(RELINC:%=-I%) $(GENINC:%=-I%) \
		$(CPPFLAGS.master)

LIBADMAPM =     -ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc
LIBXVIEW =	-L$(OPENWINHOME)/lib -lxview -lolgx -lX11 -lsocket -lnsl

# Definition of full path target definitions (based on Makefile.class)
ROOTADMINCLASSDIR =	$(ROOTADMINCLASS)/$(CLASS)
ROOTADMINCLASSPROGS =	$(PROGS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSSCRIPTS =	$(SCRIPTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTXTS =	$(TXTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTCL =	$(TCL:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSICONS =	$(ICONS:%=$(ROOTADMINCLASSDIR)/%)
ROOTCLASSACL =		$(ACL:%=$(ROOTADMINCLASSDIR)/%)
ROOTCLASSACLLOCK =	$(ACLLOCK:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSDISPLAY =	$(ADMDISPLAY:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTELLABOUT = $(ADMTELLABOUT:%=$(ROOTADMINCLASSDIR)/%)

ROOTADMINHELPDIR =	$(ROOTADMINCLASS)/locale/C/help
ROOTADMINHELPINFO =	$(HELP:%=$(ROOTADMINHELPDIR)/%)

# Following defines protections under which methods should be installed.
$(ROOTADMINCLASSPROGS) :=	FILEMODE = 0711
$(ROOTADMINCLASSDISPLAY) :=	FILEMODE = 0711
$(ROOTADMINCLASSTELLABOUT) :=	FILEMODE = 0711
$(ROOTADMINCLASSSCRIPTS) :=	FILEMODE = 0755
$(ROOTADMINCLASSTCL) 	:=	FILEMODE = 0644
$(ROOTADMINCLASSICONS) 	:=	FILEMODE = 0644
$(ROOTADMINHELPINFO)	:=	FILEMODE = 0644
$(ROOTCLASSACL) 	:=	FILEMODE = 0644
$(ROOTCLASSACLLOCK) 	:=	FILEMODE = 0644

$(ROOTADMINCLASSDIR) :=	DIRMODE = 711

# Conditional redefinition of objects based upon method
# $(LIST_CLASS)		:= OBJS = $(LIST_CLASS_OBJ)
# $(WHERE_AM_I)		:= OBJS = $(WHERE_AM_I_OBJ)
$(LIST_CLASS_PATH)	:= OBJS = $(LIST_CLASS_PATH_OBJ)
$(COMMENT_WINDOW)	:= OBJS = $(COMMENT_WINDOW_OBJ)
$(ADMTELLABOUT)		:= OBJS = $(ADMTELLABOUT_OBJ)

# $(LIST_CLASS)		:= LIBS = $(LIBADMAPM)
# $(WHERE_AM_I)		:= LIBS = $(LIBADMAPM)
$(LIST_CLASS_PATH)	:= LIBS = $(LIBADMAPM)
$(COMMENT_WINDOW)	:= LIBS = $(LIBXVIEW)
$(ADMTELLABOUT)		:= LIBS = $(LIBADMAPM)

LDLIBS +=	$(LIBS) -lintl

# No changes required below this line for adding new methods
.KEEP_STATE:

all: 		$(PROGS) $(ACLLOCK) $(ADMDISPLAY) $(TCL) $(TXTS)

$(ACLLOCK):
		$(TOUCH) $@

$(ADMDISPLAY):	../../cmd/wsh/wsh
		cp ../../cmd/wsh/wsh $@

$(PROGS):	$$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTADMINCLASSDIR) $(ROOTADMINCLASSPROGS) \
		$(ROOTADMINCLASSSCRIPTS) $(ROOTADMINHELPINFO) \
		$(ROOTCLASSACL) $(ROOTCLASSACLLOCK) $(ROOTADMINCLASSDISPLAY) \
		$(ROOTADMINCLASSTCL) $(ROOTADMINCLASSICONS)

install_h:

$(ROOTADMINCLASS)/$(CLASS)/%: %
	$(INS.file)

$(ROOTADMINCLASSDIR):
	$(INS.dir)

$(ROOTADMINHELPDIR)/%: %
	$(INS.file)

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

FRC:

include ../Makefile.targ
