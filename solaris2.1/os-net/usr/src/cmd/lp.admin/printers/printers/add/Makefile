#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp.admin/printers/printers/add/Makefile
#

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/add-ons/lp/printers/printers/add

include ../../../../Makefile.cmd

CLOBBERFILES = "Nothing to clobber"
OWNER = root
GROUP = sys

# Files that are just installed.
APPLFILES = Form.access Form.add Form.charset Form.comm.lcl \
	Form.conf.lcl Form.conf.rmt Form.pwheel Help Menu.ch_class \
	Menu.ch_forms Menu.ch_users Text.access Text.charset \
	Text.comm Text.confirm Text.error Text.pwheel
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0644

# Shell scripts - (extension intact)
SCRIPTFILES = chkstty.sh findchg.sh getclass.sh mkform.sh
SCRIPTROOT = $(SCRIPTFILES:%=$(APPLDIR)/%)
$(SCRIPTROOT) := FILEMODE = 0755

.KEEP_STATE:

all: $(APPLFILES) $(SCRIPTFILES)

install: all $(APPLDIR) $(APPLROOT) $(SCRIPTROOT)

$(APPLDIR):
	$(INS.dir)

$(APPLDIR)/%: %
	$(INS.file)

clean:

lint:

include ../../../../Makefile.targ
