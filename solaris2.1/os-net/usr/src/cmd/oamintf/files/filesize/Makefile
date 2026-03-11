#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/files/filesize/Makefile
#

include ../../../Makefile.cmd

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLFILES = Form.filesize Text.sizenok Text.sizeok  Help
ROOTADMAPPL = $(OAMBASE)/menu/files/filesize
ROOTADMFILE = $(APPLFILES:%=$(ROOTADMAPPL)/%)
CLOBBERFILES = "Nothing to clobber"

FILEMODE =	0644
DIRMODE =	0755

.KEEP_STATE:

all: $(APPLFILES)

install: all $(ROOTADMAPPL) $(ROOTADMFILE)

$(ROOTADMAPPL):
	$(INS.dir)

$(ROOTADMAPPL)/%: %
	$(INS.file)

clean:

lint:

include ../../../Makefile.targ
