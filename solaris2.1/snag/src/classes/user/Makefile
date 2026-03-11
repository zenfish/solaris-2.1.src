#
#ident	"@(#)Makefile	1.10	92/09/03 SMI"
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#
# classes/user/Makefile
#

# Define the class name
CLASS	= 	user

ACL	=	.acl
ACLLOCK =	$(ACL)lock

# Define the subdirectories
# SUBDIRS= 

all:=           TARGET= all
install:=       TARGET= install
install_h:=     TARGET= install_h
clean:=         TARGET= clean
clobber:=       TARGET= clobber
lint:=          TARGET= lint

# Define the C-program method names as target variables (one per method)
ADD_USER =		add_user
MODIFY_USER =		modify_user
DELETE_USER =		delete_user
VIEW_USER =		view_user
LIST_USERS =		list_users
ADD_DB_ENTRIES =	add_db_entries
MODIFY_DB_ENTRIES =	modify_db_entries
DELETE_DB_ENTRIES =	delete_db_entries
VIEW_DB_ENTRIES = 	view_db_entries
ADMDISPLAY =		admintool.display

# Methods that are links to other programs
ADMTELLABOUT =		admintool.tellabout
ADMTELLABOUT_LINK =	../object/$(ADMTELLABOUT)

# Define the shell script method names to be installed in the class
SCRIPTS =

# Define miscellaneous text files to be installed outside the class
HELPXTRA =		$(CLASS).info
HELP = 			$(HELPXTRA) $(CLASS).hh
HELPGXV =		$(HELPXTRA).gxv_output
HELPPOSTPROCESS =	$(HELPXTRA).postprocess
# Define miscellaneous text files to be installed in the class
TXTS =			.info.text  .$(CLASS).icon

# Define the set of C-program methods to be made (list of method targets)
MTHD_PROGS =		$(ADD_USER)		\
			$(MODIFY_USER)		\
			$(DELETE_USER)		\
			$(VIEW_USER)		\
			$(LIST_USERS)		\
			$(ADD_DB_ENTRIES)	\
			$(MODIFY_DB_ENTRIES)	\
			$(DELETE_DB_ENTRIES)	\
			$(VIEW_DB_ENTRIES)

ADMDISPLAY_PROG =	$(ADMDISPLAY)

PROGS =			$(MTHD_PROGS) $(ADMDISPLAY_PROG)

# Define the set of C-program object files created by this Makefile
ADMDISPLAY_OBJS =	user_util.o     user_ui.o        \
                        group.o         user_stubs.o   doubleclick.o  \
                        group_data.o    disp_env.o

OBJECTS =		$(MTHD_PROGS:%=%.o) $(ADMDISPLAY_OBJS)

# Define the set of C-program source files used by this Makefile
SRCS =		$(OBJECTS:.o=.c)

# Define the set of files to be cleaned up by this Makefile
CLOBBERFILES =	$(PROGS) $(ACLLOCK) *%

# Define the exported headers for this class
EXPHDRS =

include ../Makefile.classes

# Following variables define where to find header files
LOCINC =	. ../lib/libadmusr
RELINC =
GENINC =	$(OPENWINHOME)/include
CPPFLAGS =	-DSVR4 $(LOCINC:%=-I%) $(RELINC:%=-I%) $(GENINC:%=-I%) \
		$(CPPFLAGS.master)

# Following variables define where to find libraries
LOCLIB =
RELLIB =	$(ROOTADMINCLASSLIBDIR)
GENLIB =	$(OPENWINHOME)/lib

#Following variables define the libraries used by the programs
LIBADMUSR =	-ladmusr
LIBADMDB =	-ladmdb -ladmutil -lmp
LIBADMAPM =	-ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc
LIBXVIEW =	-lxview -lolgx -lX11
LIBOTHER =	-lsocket -lnsl -lgen -lintl

# Definition of full path target definitions (based on Makefile.class)
ROOTUSRINCL =		$(ROOT)/usr/include/admin
ROOTUSRINCLEXP=		$(EXPHDRS:%=$(ROOTUSRINCL)/%)
ROOTADMINCLASSDIR =	$(ROOTADMINCLASS)/$(CLASS)
ROOTADMINCLASSPROGS =	$(PROGS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSSCRIPTS =	$(SCRIPTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSLINKS =
ROOTADMINCLASSTXTS =	$(TXTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTCLASSACL 	=	$(ACL:%=$(ROOTADMINCLASSDIR)/%)
ROOTCLASSACLLOCK =	$(ACLLOCK:%=$(ROOTADMINCLASSDIR)/%)

ROOTADMINHELPDIR =	$(ROOTADMINCLASS)/locale/C/help
ROOTADMINHELPINFO =	$(HELP:%=$(ROOTADMINHELPDIR)/%)

ROOTADMINCLASSTELLABOUT = $(ADMTELLABOUT:%=$(ROOTADMINCLASSDIR)/%)

# Following defines protections under which methods should be installed.
$(ROOTUSRINCLEXP) 	:=	FILEMODE = 644
$(ROOTADMINCLASSPROGS)	:=	FILEMODE = 0711
$(ROOTADMINCLASSSCRIPTS) :=	FILEMODE = 0755
$(ROOTADMINCLASSTXTS)	:=	FILEMODE = 0644
$(ROOTADMINHELPINFO)	:=	FILEMODE = 0644
$(ROOTCLASSACL)		:=	FILEMODE = 0644
$(ROOTCLASSACLLOCK)	:=	FILEMODE = 0644

$(ROOTADMINCLASSDIR)	:=	DIRMODE = 711

# Conditional redefinition of objects based upon method
$(ADD_USER)		:= OBJS = $(ADD_USER).o
$(MODIFY_USER)		:= OBJS = $(MODIFY_USER).o
$(DELETE_USER)		:= OBJS = $(DELETE_USER).o
$(VIEW_USER)		:= OBJS = $(VIEW_USER).o
$(LIST_USERS)		:= OBJS = $(LIST_USERS).o
$(ADD_DB_ENTRIES)	:= OBJS = $(ADD_DB_ENTRIES).o
$(MODIFY_DB_ENTRIES)	:= OBJS = $(MODIFY_DB_ENTRIES).o
$(DELETE_DB_ENTRIES)	:= OBJS = $(DELETE_DB_ENTRIES).o
$(VIEW_DB_ENTRIES)	:= OBJS = $(VIEW_DB_ENTRIES).o
$(ADMDISPLAY)		:= OBJS = $(ADMDISPLAY_OBJS)

# Conditional redefinition of libraries based upon method
$(ADMDISPLAY_PROG)	:= LIBS = $(LIBADMUSR) $(LIBADMDB) $(LIBXVIEW)	\
				  $(LIBADMAPM) $(LIBOTHER)
$(MTHD_PROGS)		:= LIBS = $(LIBADMUSR) $(LIBADMDB) $(LIBADMAPM) \
				  $(LIBOTHER)

LDLIBS +=	$(LOCLIB:%=-L%) $(RELLIB:%=-L%) $(GENLIB:%=-L%) $(LIBS)

# Installation of links and normal programs must be handled by different
# install rules.  These are covered by the following conditionals.
$(ROOTADMINCLASSTELLABOUT)	:= INS.file = $(RM) $(ROOTADMINCLASSTELLABOUT); $(SYMLINK) $(ADMTELLABOUT_LINK) $(ROOTADMINCLASSTELLABOUT)

# No changes required below this line for adding new methods
.KEEP_STATE:

all: 		$(PROGS) $(ACLLOCK) $(TXTS) 
#		 $(SUBDIRS)

# Following rule triggers only at build/install time - It takes as input the
# files produced by gxv (devGuide) that have been saved under an alternate
# name, modifies them, and produces as output a new version with the same name
# as the file originally produced by gxv.  It assumes that its input files
# (*.gxv_output) have already been gotten out of sccs.  
$(HELPXTRA):	$(HELPGXV) $(HELPPOSTPROCESS)
		sed -f $(HELPPOSTPROCESS) < $(HELPGXV) > $@

# Following rule triggers only at development time - When it senses that gxv
# (devGuide) has been executed recently, it saves some of the files output by
# gxv under an alternate name.  The rule is not supposed to trigger at build
# time -- but may do so if *.gxv_output was gotten out of sccs after *_ui.h.
# If this happens, the `cp` will fail, `make` will ignore the failure, and no
# harm will be done.  
$(HELPGXV):	user_ui.h
		?-cp  $(HELPXTRA) $(HELPGXV)

meth:		$(MTHD_PROGS)

$(ACLLOCK):
		$(TOUCH) $@

FRC:

$(PROGS):	$$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTADMINCLASSDIR) $(ROOTADMINCLASSPROGS) \
		$(ROOTADMINCLASSSCRIPTS) $(ROOTADMINCLASSLINKS) \
		$(ROOTADMINCLASSTXTS)	 $(ROOTCLASSACL)	\
		$(ROOTCLASSACLLOCK)	 			\
		$(ROOTADMINHELPINFO)	 $(ROOTADMINCLASSTELLABOUT) \
#		$(SUBDIRS)

install_h:	$(ROOTUSRINCLEXP) 
#		$(SUBDIRS)

install_meth:	$(ROOTADMINCLASSDIR) $(ROOTADMINCLASSPROGS) \
		$(ROOTADMINCLASSSCRIPTS) $(ROOTADMINCLASSLINKS)

$(ROOTUSRINCL)/%: %
	$(INS.file)

$(ROOTADMINCLASS)/$(CLASS)/%: %
	$(INS.file)

$(ROOTADMINCLASSDIR):
	$(INS.dir)

$(ROOTADMINHELPDIR)/%: %
	$(INS.file)

$(ADMTELLABOUT): FRC

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

include ../Makefile.targ

# $(SUBDIRS): FRC
#	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

