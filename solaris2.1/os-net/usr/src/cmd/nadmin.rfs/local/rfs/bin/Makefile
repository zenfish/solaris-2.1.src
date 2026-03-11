#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/nadmin.rfs/local/rfs/bin/Makefile
#

APPLDIR = $(ROOT)/usr/sadm/sysadm/menu/netservices/remote_files/local/rfs/bin

# Files that are just installed. (uncompiled shell scripts)
APPLFILES = auto_attr auto_mod imm_attr imm_mod ls_resource \
	rf_list rf_share rf_unshare
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0755
CLOBBERFILES = "Nothing to clobber"

include ../../../../Makefile.cmd

.KEEP_STATE:

all: $(APPLFILES) 

install: all $(APPLDIR) $(APPLROOT) 

$(APPLDIR):
	$(INS.dir)

$(APPLDIR)/%: %
	$(INS.file)

clean:

lint:

include ../../../../Makefile.targ
