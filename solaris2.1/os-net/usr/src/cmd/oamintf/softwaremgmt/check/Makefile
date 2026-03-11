#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/softwaremgmt/check/Makefile
#

DIR = check
READAPPLFILES = Form.inst Form.orig Form.spool Help
EXECAPPLFILES = task.inst task.orig task.spool check.menu
APPLFILES = $(READAPPLFILES) $(EXECAPPLFILES)
ROOTADMAPPL = $(ROOT)/usr/sadm/sysadm/menu/softwaremgmt/$(DIR)
ROOTADMFILE = $(APPLFILES:%=$(ROOTADMAPPL)/%)
CLOBBERFILES = "Nothing to clobber"

include ../../../Makefile.cmd

$(READAPPLFILES:%=$(ROOTADMAPPL)/%) := FILEMODE =	0644
$(EXECAPPLFILES:%=$(ROOTADMAPPL)/%) := FILEMODE =	0755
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
