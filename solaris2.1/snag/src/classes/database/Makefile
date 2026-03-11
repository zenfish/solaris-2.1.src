#
#ident	"@(#)Makefile	1.33	92/09/02 SMI"
#
# Copyright (c) 1991, 1992 by Sun Microsystems, Inc.
#

# Define the class name
CLASS = 	database
CLASS_VERS =	2.0
ACL	=	.acl
ACLLOCK	=	$(ACL)lock

# Define the executables we'll point to in a common class
ADMTELLABOUT = 	admintool.tellabout
ADMTELLABOUT_LINK = ../object/$(ADMTELLABOUT)

# Define the shell script method names to be installed in the class
SCRIPTS =

# Define miscellaneous text files to be installed in the class
TXTS =	

# Define the set of C-program methods to be made (list of method targets)
PROGS =		method

LINKS =		get_aliases_entry \
		get_auto_home_entry \
		get_bootparams_entry \
		get_cred_entry \
		get_ethers_entry \
		get_groups_entry \
		get_hosts_entry \
		get_netgroup_entry \
		get_netmasks_entry \
		get_networks_entry \
		get_passwd_entry \
		get_protocols_entry \
		get_rpc_entry \
		get_services_entry \
		get_timezone_entry \
		list_aliases \
		list_auto_home \
		list_bootparams \
		list_cred \
		list_ethers \
		list_groups \
		list_hosts \
		list_netgroup \
		list_netmasks \
		list_networks \
		list_passwd \
		list_protocols \
		list_rpc \
		list_services \
		list_timezone \
		remove_aliases_entry \
		remove_auto_home_entry \
		remove_bootparams_entry \
		remove_cred_entry \
		remove_ethers_entry \
		remove_groups_entry \
		remove_hosts_entry \
		remove_netgroup_entry \
		remove_netmasks_entry \
		remove_networks_entry \
		remove_passwd_entry \
		remove_protocols_entry \
		remove_rpc_entry \
		remove_services_entry \
		remove_timezone_entry \
		set_aliases_entry \
		set_auto_home_entry \
		set_bootparams_entry \
		set_cred_entry \
		set_ethers_entry \
		set_groups_entry \
		set_hosts_entry \
		set_netgroup_entry \
		set_netmasks_entry \
		set_networks_entry \
		set_passwd_entry \
		set_protocols_entry \
		set_rpc_entry \
		set_services_entry \
		set_timezone_entry

METHOD_LINK =	./method

# Define the set of C-program object files created by this Makefile

OBJS = method.o
OBJECTS =	method.o

# Define the set of C-program source files used by this Makefile
SRCS =		$(OBJECTS:.o=.c)

# Define the set of files to be cleaned up by this Makefile
CLOBBERFILES =	$(PROGS) $(ACLLOCK) *%

# Define the exported headers for this class
EXPHDRS =	cl_database_parms.h cl_database_errs.h

include ../Makefile.classes

# Following variables define where to find header files
LOCINC =	.
RELINC =	../lib/libadmdb
GENINC =	
CPPFLAGS =	$(LOCINC:%=-I%) $(RELINC:%=-I%) $(GENINC:%=-I%) \
		$(CPPFLAGS.master)

LIBADMAPM =     -ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc
LIBADMDB =	-L$(ROOTADMINCLASSLIBDIR) -ladmdb -ladmutil $(LIBADMAPM) \
		-lsocket -lnsl -lgen

$(PROGS) := LDFLAGS += -R$(ROOTADMINCLASSLIBDIR:$(ROOT)%=%)

# Definition of full path target definitions (based on Makefile.class)
ROOTUSRINCL =		$(ROOT)/usr/include/admin
ROOTUSRINCLEXP=		$(EXPHDRS:%=$(ROOTUSRINCL)/%)
ROOTADMINCLASSDIR =	$(ROOTADMINCLASS)/$(CLASS).$(CLASS_VERS)
ROOTADMINCLASSPROGS =	$(PROGS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSLINKS =	$(LINKS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSSCRIPTS =	$(SCRIPTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTCLASSACL =		$(ACL:%=$(ROOTADMINCLASSDIR)/%)
ROOTCLASSACLLOCK =	$(ACLLOCK:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTXTS =	$(TXTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTELLABOUT = $(ADMTELLABOUT:%=$(ROOTADMINCLASSDIR)/%)

# Following defines protections under which methods should be installed.
$(ROOTUSRINCLEXP) 	:=	FILEMODE = 644
$(ROOTADMINCLASSPROGS)	:=	FILEMODE = 0711
$(ROOTADMINCLASSSCRIPTS) :=	FILEMODE = 0755
$(ROOTCLASSACL) 	:=	FILEMODE = 0644
$(ROOTCLASSACLLOCK) 	:=	FILEMODE = 0644

$(ROOTADMINCLASSDIR)	:=	DIRMODE = 711

LIBS = $(LIBADMDB)

# Installation of links and normal programs must be handled by different
# install rules.  These are covered by the following conditionals.
$(ROOTADMINCLASSLINKS)	:= INS.file = $(RM) $@; $(SYMLINK) $(METHOD_LINK) $@

$(ROOTADMINCLASSTELLABOUT)	:= INS.file = \
$(RM) $(ROOTADMINCLASSTELLABOUT); $(SYMLINK) $(ADMTELLABOUT_LINK) $(ROOTADMINCLASSTELLABOUT)

LDLIBS += $(LIBS) -lintl

# No changes required below this line for adding new methods
.KEEP_STATE:

all: 		$(PROGS) $(ACLLOCK)

$(ACLLOCK):
		$(TOUCH) $@

$(PROGS):	$$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTADMINCLASSDIR) \
		$(ROOTADMINCLASSPROGS) $(ROOTADMINCLASSLINKS) \
		$(ROOTCLASSACL) $(ROOTCLASSACLLOCK) \
		$(ROOTADMINCLASSTELLABOUT)

install_h:	$(ROOTUSRINCLEXP)

$(ROOTUSRINCL)/%: %
	$(INS.file)

$(ROOTADMINCLASS)/$(CLASS).$(CLASS_VERS)/%: %
	$(INS.file)

$(ROOTADMINCLASSDIR):
	$(INS.dir)

$(LINKS) $(ADMTELLABOUT): FRC

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

include ../Makefile.targ

FRC:
