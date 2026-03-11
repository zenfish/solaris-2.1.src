#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp.admin/printers/operations/Makefile
#

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/add-ons/lp/printers/operations

include ../../../Makefile.cmd

CLOBBERFILES = "Nothing to clobber"
OWNER = root
GROUP = sys

# Files that are just installed.
APPLFILES = Form.accept Form.default Form.disable Form.enable \
	Form.mount Form.reject Form.start Form.status Form.stop \
	Form.unmount Help Menu.caccept Menu.cdefault Menu.cdisable \
	Menu.cenable Menu.cmountf Menu.creject Menu.opers \
	Text.startfail Text.stopfail operation.menu startfailed.t \
	stopfailed.t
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
