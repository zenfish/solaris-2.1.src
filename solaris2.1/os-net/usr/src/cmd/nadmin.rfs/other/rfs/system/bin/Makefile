#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/nadmin.rfs/other/rfs/system/bin/Makefile
#

APPLDIR = $(ROOT)/usr/sadm/sysadm/menu/netservices/remote_files/other/rfs/system/bin
TXTS = system.mk

include ../../../../../Makefile.cmd

# compiled programs
PROG = getaddr
$(PROG) := LDLIBS += -lnsl
ROOTPROG = $(PROG:%=$(APPLDIR)/%)
$(ROOTPROG) := FILEMODE = 0755

# Uncompiled shell scripts that are just installed.
APPLFILES = act_nserve add_member add_passwd call_addr ck_primary del_member \
	del_passwd find_trans get_passwd get_primary get_tps line_num \
	primary rfs_nserve
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0755


.KEEP_STATE:

all: $(TXTS) $(PROG) $(APPLFILES)

install: all $(APPLDIR) $(ROOTPROG) $(APPLROOT)

$(APPLDIR):
	$(INS.dir)

$(APPLDIR)/% $(ROOTPROG)/%: %
	$(INS.file)

clean:
	$(RM) $(PROG).o

lint: lint_PROG

include ../../../../../Makefile.targ
