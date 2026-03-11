#
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# lib/libc2
#
LIBRARY= libc2.a 

OBJECTS=audit_acct.o audit_clri.o audit_fsck.o audit_fsdb.o audit_halt.o \
	audit_init.o audit_login.o audit_logins.o audit_ncheck.o \
	audit_newgrp.o audit_passwd.o audit_pmadm.o audit_pt_chmod.o \
	audit_reboot.o audit_sacadm.o audit_su.o audit_sulogin.o \
	audit_priocntl.o

#VERS = .1
#CLOBBERFILES += libc2.so

# include library definitions
include ../Makefile.lib
#
# to enable printfs from the stubs library uncomment the next line
#CFLAGS += -DC2_DEBUG
#DYNLIBS=	$(DYNLIB:%=$(ROOTLIBDIR)/%)


.KEEP_STATE:

#all: $(DYNLIB)
all: $(LIBS)


#install: all $(DYNLIBS)
#	$(INS) -f $(ROOT)/usr/lib -m 644 -u bin -g bin libc2.so$(VERS)
install: all $(ROOTLIBS)

# include library targets
include ../Makefile.targ
