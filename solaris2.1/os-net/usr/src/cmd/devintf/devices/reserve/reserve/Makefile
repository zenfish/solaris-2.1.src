#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/devintf/devices/reserve/reserve/Makefile
#


OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/menu/devices/devices/reserve/reserve

include ../../../../Makefile.cmd

# Files that are just installed.
APPLFILES = Form.reserve Text.c_rsv Help
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0640

# shell scripts - that are not renamed
SHFILES = listavails
ROOTSHFILES = $(SHFILES:%=$(APPLDIR)/%)
$(ROOTSHFILES) := FILEMODE = 0750

TXTS = reserve.mk

DIRMODE =	0755
CLOBBERFILES = "Nothing to clobber"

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
