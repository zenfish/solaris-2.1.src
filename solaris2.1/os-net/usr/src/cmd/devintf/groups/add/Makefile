#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/devintf/groups/add/Makefile
#


OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/menu/devices/groups/add

# Files that are just installed.
APPLFILES = Form.add Text.c_add Help
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0640
CLOBBERFILES = "Nothing to clobber"

include ../../../Makefile.cmd

TXTS = add.mk

DIRMODE =	0755

.KEEP_STATE:

all: $(APPLFILES) $(TXTS)

install: all $(APPLDIR) $(APPLROOT)

$(APPLDIR):
	$(INS.dir)

$(APPLDIR)/%: %
	$(INS.file)

clean:

lint:

include ../../../Makefile.targ
