#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp.admin/printers/requests/Makefile
#

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/add-ons/lp/printers/requests

include ../../../Makefile.cmd

CLOBBERFILES = "Nothing to clobber"
OWNER = root
GROUP = sys

# Files that are just installed.
APPLFILES = Form.cancel Form.hold Form.move Form.release Form.resume \
	Help Menu.pr.ch Menu.pr.q.ch Menu.requests Menu.rq.ch \
	Menu.usr.rq.ch Text.error
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0644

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
