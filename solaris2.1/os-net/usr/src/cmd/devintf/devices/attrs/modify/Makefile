#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/devintf/devices/attrs/modify/Makefile
#


OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/menu/devices/devices/attrs/modify

# Files that are just installed.
APPLFILES = Form.modify Text.c_modify Help
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0640

include ../../../../Makefile.cmd

TXTS = modify.mk

DIRMODE =	0755
CLOBBERFILES = "Nothing to clobber"

.KEEP_STATE:

all: $(APPLFILES) $(TXTS)

install: all $(APPLDIR) $(APPLROOT)

$(APPLDIR):
	$(INS.dir)

$(APPLDIR)/%: %
	$(INS.file)

clean:

lint:

include ../../../../Makefile.targ
