#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/files/defaults/Makefile
#

include ../../../Makefile.cmd

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLFILES = Form.add Form.add2 Form.display Form.modify \
	Form.modify2 Form.remove Text.display Text.adddef \
	defaults.menu  Help
ROOTADMAPPL = $(OAMBASE)/menu/files/defaults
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
