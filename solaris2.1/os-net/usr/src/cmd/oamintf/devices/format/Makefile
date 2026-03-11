#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/devices/format/Makefile
#

APPLFILES = Help Menu.format Form.format Text.format Text.fmtok \
	Text.fmterr
DIR = format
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
