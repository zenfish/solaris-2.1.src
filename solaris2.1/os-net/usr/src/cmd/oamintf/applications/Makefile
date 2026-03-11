#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/applications/Makefile
#

APPLFILES = Help appl.menu
ROOTADMAPPL = $(ROOT)/usr/sadm/sysadm/menu/applmgmt
ROOTADMFILE = $(APPLFILES:%=$(ROOTADMAPPL)/%)
CLOBBERFILES = "Nothing to clobber"

include ../../Makefile.cmd

FILEMODE =	0644
DIRMODE =	0755

.KEEP_STATE:

all: $(APPLFILES) applications.mk

install: all $(ROOTADMAPPL) $(ROOTADMFILE)

$(ROOTADMAPPL):
	$(INS.dir)

$(ROOTADMAPPL)/%: %
	$(INS.file)

clean:

lint:

include ../../Makefile.targ
