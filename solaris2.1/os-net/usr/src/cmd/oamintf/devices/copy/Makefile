#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/devices/copy/Makefile
#

APPLFILES = Help copy.menu Form.diskette Text.copy1 Text.copy2 \
	Text.copy3 Text.cperr1 Text.cperr2 Text.cperr3

DIR = copy
ROOTADMAPPL = $(ROOT)/usr/sadm/sysadm/menu/devices/$(DIR)
ROOTADMFILE = $(APPLFILES:%=$(ROOTADMAPPL)/%)
CLOBBERFILES = "Nothing to clobber"

include ../../../Makefile.cmd

TXTS = $(DIR).mk Prototype

FILEMODE =	0644
DIRMODE =	0755

.KEEP_STATE:

all: $(APPLFILES) $(TXTS)

install: all $(ROOTADMAPPL) $(ROOTADMFILE)

$(ROOTADMAPPL):
	$(INS.dir)

$(ROOTADMAPPL)/%: %
	$(INS.file)

clean:

lint:

include ../../../Makefile.targ
