#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/nadmin.nfs/setup/nfs/Makefile
#

APPLDIR = $(ROOT)/usr/sadm/sysadm/menu/netservices/remote_files/setup/nfs

# Files that are just installed.
APPLFILES = Menu.setup Help
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0644
CLOBBERFILES = "Nothing to clobber"

include ../../../Makefile.cmd

.KEEP_STATE:

all: $(APPLFILES)

install: all $(APPLDIR) $(APPLROOT)

$(APPLDIR):
	$(INS.dir)

$(APPLDIR)/%: %
	$(INS.file)
clean:

lint:

include ../../../Makefile.targ
