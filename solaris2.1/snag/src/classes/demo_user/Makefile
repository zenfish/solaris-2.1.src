#
#ident  "@(#)Makefile 1.0 90/11/12 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Define the class name
CLASS   =	user
ACL	=	.acl
ACLLOCL	=	$(ACL)lock

all:=		TARGET= all
install:=	TARGET= install
install_h:=	TARGET= install_h
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

# Define the C-program method names as target variables (one per method)
ADDUSER	=	adduser
RM_HOMEDIR =	rm_homedir
RMUSER =	rmuser
SETUP_FILES =	setup_files
SETUP_HOMEDIR =	setup_homedir

RC =		display.t
ADMDISPLAY =	admintool.display
ADMTELLABOUT =	admintool.tellabout
HELP =		$(CLASS).info

# Define miscellaneous text files to be installed in the class
ICONS =		usermgr.mask.icon usermgr.mono.icon
SMALLICON =	.user.icon
TXTS =		$(RC) .info.text $(ICONS) $(SMALLICON)

#Define the object files for each C-program method to be built
ADDUSEROBJ =	adduser.o
RMUSEROBJ =	rmuser.o
RMHDOBJ =	rm_homedir.o
FILESOBJ =	setup_files.o
HOMEDIROBJ =	setup_homedir.o

# Define the set of C-program methods to be made (list of method targets)
PROGS =		$(ADDUSER) $(RM_HOMEDIR) $(RMUSER) \
		$(SETUP_FILES) $(SETUP_HOMEDIR)

# Define the set of C-program object files created by this Makefile
OBJECTS =	$(ADDUSEROBJ) $(RMUSEROBJ) $(RMHDOBJ) $(FILESOBJ) \
		$(HOMEDIROBJ)
# Define the set of C-program source files user by this Makefile
SRCS =		$(OBJECTS:.o=.c)

# Define the set of files to be cleaned up by this Makefile
CLOBBERFILES =	$(PROGS) $(ACLLOCK) *%

# Define the exported headers for this class
EXPHDRS =	cl_user_parms.h cl_user_errs.h

include ../Makefile.classes

# Following variables define where to find header files
LOCINC   =	.
RELINC  =	../database ../lib/libadmutil
GENINC  =
CPPFLAGS =	$(LOCINC:%=-I%) $(RELINC:%=-I%) $(GENINC:%=-I%) \
		$(CPPFLAGS.master)

LIBADMAPM =	-ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc
LIBADMUTIL =	-L$(ROOTADMINCLASSLIBDIR) -ladmutil -lsocket -lnsl -lgen
LIBSOCKET = 	-lsocket -lnsl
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
ROOTADMINCLASSDISPLAY =	$(ADMDISPLAY:%=$(ROOTADMINCLASSDIR)/%)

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

$(ROOTADMINCLASSDIR) :=	DIRMODE = 711

# Conditional redefinition of objects based upon method
$(ADDUSER)		:=	OBJS =	$(ADDUSEROBJ)
$(RMUSER)		:=	OBJS =	$(RMUSEROBJ)
$(RM_HOMEDIR)		:=	OBJS =	$(RMHDOBJ)
$(SETUP_FILES)		:=	OBJS =	$(FILESOBJ)
$(SETUP_HOMEDIR)	:=	OBJS =	$(HOMEDIROBJ)

# Conditional redefinition of libraries based upon method
$(ADDUSER)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(RMUSER)		:=	LIBS =	$(LIBADMAPM) $(LIBADMUTIL)
$(RM_HOMEDIR)		:=	LIBS =	$(LIBADMAPM)
$(SETUP_FILES)		:=	LIBS =	$(LIBADMAPM)
$(SETUP_HOMEDIR)	:=	LIBS =	$(LIBADMAPM)

LDLIBS +=       $(LIBS) -lintl

# No changes required below this line for adding new methods
.KEEP_STATE:

all: 		$(PROGS) $(ACLLOCK) $(ADMDISPLAY) $(TXTS)

meth:		$(PROGS)

$(ACLLOCK):
		$(TOUCH) $@

$(ADMDISPLAY):  FRC
		cp ../../cmd/wsh/wsh $@

FRC:

$(PROGS):       $$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)
 
install:        all $(ROOTADMINCLASSDIR) $(ROOTADMINCLASSPROGS) \
		$(ROOTADMINCLASSSCRIPTS) $(ROOTADMINCLASSLINKS) \
		$(ROOTADMINCLASSTXTS)    $(ROOTCLASSACL)        \
		$(ROOTCLASSACLLOCK)      $(ROOTADMINCLASSDISPLAY) \
		$(ROOTADMINHELPINFO)     \
 
install_h:      $(ROOTUSRINCLEXP)
 
install_meth:   $(ROOTADMINCLASSDIR) $(ROOTADMINCLASSPROGS) \
		$(ROOTADMINCLASSSCRIPTS) $(ROOTADMINCLASSLINKS)

$(ROOTUSRINCL)/%: %
	$(INS.file)
 
$(ROOTADMINCLASS)/$(CLASS)/%: %
	$(INS.file)
 
$(ROOTADMINCLASSDIR):
	$(INS.dir)
 
$(ROOTADMINHELPDIR)/%: %
	$(INS.file)
 
$(NISINIT):
	$(RM) $(NISINIT); $(SYMLINK) $(NISINIT_LINK) $(NISINIT)
 
lint:           lint_SRCS
 
clean:
	$(RM) $(OBJECTS)
 
include ../Makefile.targ
 
FRC:

