#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/files/make/Makefile
#

include ../../../Makefile.cmd

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLFILES = Form.make Form.make2 Form.mntpt Form.s5 Form.s52 \
	Form.ufs Form.ufs2 Form.existsfs Text.make Help
ROOTADMAPPL = $(OAMBASE)/menu/files/make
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
