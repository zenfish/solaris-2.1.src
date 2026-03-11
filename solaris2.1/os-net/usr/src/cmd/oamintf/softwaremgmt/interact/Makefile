#
#ident	"@(#)Makefile	1.2	90/05/08 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/softwaremgmt/interact/Makefile
#

DIR = interact
APPLFILES = Form.interact Help
ROOTADMAPPL = $(ROOT)/usr/sadm/sysadm/menu/softwaremgmt/$(DIR)
ROOTADMFILE = $(APPLFILES:%=$(ROOTADMAPPL)/%)
CLOBBERFILES = "Nothing to clobber"

include ../../../Makefile.cmd

FILEMODE =	0644
DIRMODE =	0755

.KEEP_STATE:

all: $(APPLFILES) $(DIR).mk

install: all $(ROOTADMAPPL) $(ROOTADMFILE)

$(ROOTADMAPPL):
	$(INS.dir)

$(ROOTADMAPPL)/%: %
	$(INS.file)

clean:

lint:

include ../../../Makefile.targ
