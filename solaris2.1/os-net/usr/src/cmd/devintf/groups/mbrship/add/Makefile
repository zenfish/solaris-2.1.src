#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/devintf/groups/mbrship/add/Makefile
#


OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/menu/devices/groups/mbrship/add

include ../../../../Makefile.cmd

# Files that are just installed.
APPLFILES = Form.add Text.c_add Help
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0640
CLOBBERFILES = "Nothing to clobber"

# Shell scripts - not renamed.
SHFILES = xisinlist xorlists
ROOTSHFILES = $(SHFILES:%=$(APPLDIR)/%)
$(ROOTSHFILES) := FILEMODE = 0750


TXTS = add.mk

DIRMODE =	0755

.KEEP_STATE:

all: $(APPLFILES) $(SHFILES) $(TXTS)

install: all $(APPLDIR) $(APPLROOT) $(ROOTSHFILES)

$(APPLDIR):
	$(INS.dir)

$(APPLDIR)/%: %
	$(INS.file)

clean:

lint:

include ../../../../Makefile.targ
