#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/nadmin.rfs/other/rfs/control/bin/Makefile
#

APPLDIR = $(ROOT)/usr/sadm/sysadm/menu/netservices/remote_files/other/rfs/control/bin

# Uncompiled shell scripts that are just installed.
APPLFILES = get_second get_tps ns_pass rfs_run rfs_stop
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0755
CLOBBERFILES = "Nothing to clobber"

include ../../../../../Makefile.cmd

.KEEP_STATE:

all: $(APPLFILES)

install: all $(APPLDIR) $(APPLROOT)

$(APPLDIR):
	$(INS.dir)

$(APPLDIR)/%: %
	$(INS.file)

clean:

lint:

include ../../../../../Makefile.targ
