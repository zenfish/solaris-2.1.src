#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp.admin/printers/filters/Makefile
#

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/add-ons/lp/printers/filters

include ../../../Makefile.cmd

CLOBBERFILES = "Nothing to clobber"
OWNER = root
GROUP = sys

# Files that are just installed.
APPLFILES = Form.add Form.add.2 Form.list Form.mod2 Form.modify \
	Form.modify.1 Form.modify.2 Form.modify.3 Form.options \
	Form.remove Form.restore Help Menu.filter.ch Menu.filters \
	Menu.opt.ch Menu.pr.ch Menu.template Text.error Text.filt.ls \
	Text.filter.ch filter.ch printers.ch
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
