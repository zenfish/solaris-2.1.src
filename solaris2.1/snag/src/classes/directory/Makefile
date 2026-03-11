#
# @(#)Makefile 1.6 92/08/27 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#

# Define the class name
CLASS	= 	directory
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
CREATE_DIR =		create_dir
REMOVE_DIR =		remove_dir
MODIFY_DIR =		modify_dir
VIEW_DIR =		view_dir

# No UI for this class, hence no HELP
#HELP =		$(CLASS).info
HELP =

# Methods that are links to other programs

# Define the shell script method names to be installed in the class
SCRIPTS =

# Define miscellaneous text files to be installed in the class

# Define the object files for each C-program method to be built
CREATE_DIR_OBJ =	create_dir.o ../system/mkdir_path.o copy_files.o
REMOVE_DIR_OBJ =	remove_dir.o
MODIFY_DIR_OBJ =	modify_dir.o
VIEW_DIR_OBJ =		view_dir.o

# Define the set of C-program methods to be made (list of method targets)
PROGS =		$(CREATE_DIR) \
		$(REMOVE_DIR) \
		$(MODIFY_DIR) \
		$(VIEW_DIR)

# Define the set of C-program object files created by this Makefile
OBJECTS =	$(CREATE_DIR_OBJ) \
		$(REMOVE_DIR_OBJ) \
		$(MODIFY_DIR_OBJ) \
		$(VIEW_DIR_OBJ)

# Define the set of C-program source files used by this Makefile
SRCS =		$(OBJECTS:.o=.c)

# Define the set of files to be cleaned up by this Makefile
CLOBBERFILES =	$(PROGS) $(ACLLOCK) *%

# Define the exported headers for this class
EXPHDRS =	cl_directory_parms.h cl_directory_errs.h

include ../Makefile.classes

# Following variables define where to find header files
LOCINC =	.
RELINC =	../user $(ROOT)/usr/include/admin ../system
GENINC =	
CPPFLAGS =	$(LOCINC:%=-I%) $(RELINC:%=-I%) $(GENINC:%=-I%) \
		$(CPPFLAGS.master)

LIBADMAPM =	-ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc
LIBADMUTIL =	-L$(ROOTADMINCLASSLIBDIR) -ladmutil -lsocket -lnsl -lgen
LIBELF =	-lelf

# Definition of full path target definitions (based on Makefile.class)
ROOTUSRINCL =		$(ROOT)/usr/include/admin
ROOTUSRINCLEXP=		$(EXPHDRS:%=$(ROOTUSRINCL)/%)
ROOTADMINCLASSDIR =	$(ROOTADMINCLASS)/$(CLASS)
ROOTADMINCLASSPROGS =	$(PROGS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSSCRIPTS =	$(SCRIPTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTXTS =	$(TXTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTCLASSACL 	=	$(ACL:%=$(ROOTADMINCLASSDIR)/%)
ROOTCLASSACLLOCK =	$(ACLLOCK:%=$(ROOTADMINCLASSDIR)/%)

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

$(ROOTADMINCLASSDIR) :=	DIRMODE = 711

# Conditional redefinition of objects based upon method
$(CREATE_DIR)	:= OBJS = $(CREATE_DIR_OBJ)
$(REMOVE_DIR)	:= OBJS = $(REMOVE_DIR_OBJ)
$(MODIFY_DIR)	:= OBJS = $(MODIFY_DIR_OBJ)
$(VIEW_DIR)	:= OBJS = $(VIEW_DIR_OBJ)

# Conditional redefinition of libraries based upon method
$(CREATE_DIR)		:= LIBS	= $(LIBADMAPM)
$(REMOVE_DIR)		:= LIBS	= $(LIBADMAPM)
$(MODIFY_DIR)		:= LIBS	= $(LIBADMAPM)
$(VIEW_DIR)		:= LIBS	= $(LIBADMAPM)

# Installation of links and normal programs must be handled by different
# install rules.  These are covered by the following conditionals.
# $(ROOTADMINCLASSPROGS)	:= INS_RULE = $(INS.FILE)
# $(ROOTADMINCLASSSCRIPTS)	:= INS_RULE = $(INS.FILE)
# $(ROOTADMINCLASSTXTS)		:= INS_RULE = $(INS.FILE)
# $(ROOTCLASSACL)		:= INS_RULE = $(INS.FILE)
# $(ROOTCLASSACLLOCK)		:= INS_RULE = $(INS.FILE)
# $(ROOTNISINIT)	:= INS_RULE = -$(RM) $@; $(SYMLINK) $(NISINIT_LINK)  $@

LDLIBS +=	$(LIBS) -lintl

# No changes required below this line for adding new methods
.KEEP_STATE:

all: 		$(PROGS) $(ACLLOCK) $(TXTS) 
#		 $(SUBDIRS)

meth:		$(PROGS)

$(ACLLOCK):
		$(TOUCH) $@

FRC:

$(PROGS):	$$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTADMINCLASSDIR) $(ROOTADMINCLASSPROGS) \
		$(ROOTADMINCLASSSCRIPTS) $(ROOTADMINCLASSLINKS) \
		$(ROOTADMINCLASSTXTS)	 $(ROOTCLASSACL)	\
		$(ROOTCLASSACLLOCK)	 $(ROOTADMINCLASSDISPLAY) \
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

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

include ../Makefile.targ

# $(SUBDIRS): FRC
#	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
