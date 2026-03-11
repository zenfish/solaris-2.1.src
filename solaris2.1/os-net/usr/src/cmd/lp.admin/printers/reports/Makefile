#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp.admin/printers/reports/Makefile
#

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/add-ons/lp/printers/reports

include ../../../Makefile.cmd

CLOBBERFILES = "Nothing to clobber"
OWNER = root
GROUP = sys

# Files that are just installed.
APPLFILES = Form.fonts Form.forms Form.printers Form.requests \
	Form.service Form.wheels Help Menu.form.ch Menu.pr.ch \
	Menu.pr.q.ch Menu.reports Menu.rq.ch Menu.usr.rq.ch \
	Menu.wheel.ch Text.error Text.form.stat Text.pr.stat \
	Text.rq.stat Text.wh.stat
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
