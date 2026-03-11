#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp.admin/printers/forms/Makefile
#

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/add-ons/lp/printers/forms

include ../../../Makefile.cmd

CLOBBERFILES = "Nothing to clobber"
OWNER = root
GROUP = sys

# Files that are just installed.
APPLFILES = Form.add Form.list Form.mod2 Form.modify Form.remove \
	Help Menu.form.ch Menu.forms Text.error Text.form.ls \
	alert.sh alert.vars describe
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
