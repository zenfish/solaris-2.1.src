#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/devintf/devices/attrs/list/Makefile
#


OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/menu/devices/devices/attrs/list

# Files that are just installed.
APPLFILES = fmt.awk maxcol.awk Form.list Text.list Help
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0640

include ../../../../Makefile.cmd

TXTS = list.mk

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
