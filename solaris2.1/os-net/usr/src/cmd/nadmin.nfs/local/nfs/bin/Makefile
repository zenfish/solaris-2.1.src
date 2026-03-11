#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/nadmin.nfs/local/nfs/bin/Makefile
#

APPLDIR = $(ROOT)/usr/sadm/sysadm/menu/netservices/remote_files/local/nfs/bin

# Files that are just installed. (uncompiled shell scripts)
APPLFILES = a_att auto_attr auto_mod imm_attr ls_resource new_nflist \
	nf_list nf_share nf_unshare valid_client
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
