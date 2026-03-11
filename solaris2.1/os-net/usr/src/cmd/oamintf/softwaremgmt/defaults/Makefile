#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/softwaremgmt/defaults/Makefile
#

DIR = defaults
APPLFILES = Menu.logins defaults.menu Form.sd_add Form.sd_list \
	Form.sd_mod Form.sd_remove Help
ROOTADMAPPL = $(ROOT)/usr/sadm/sysadm/menu/softwaremgmt/$(DIR)
# ROOTVARDIRS needed by defaults.
ROOTVARINS  = $(ROOT)/var/sadm/install
ROOTVARDIRS = $(ROOTVARINS) $(ROOTVARINS)/admin
ROOTADMFILE = $(APPLFILES:%=$(ROOTADMAPPL)/%)
CLOBBERFILES = "Nothing to clobber"

DIRS = $(ROOTADMAPPL) $(ROOTVARDIRS)

include ../../../Makefile.cmd

FILEMODE =	0644
DIRMODE =	0755

.KEEP_STATE:

all: $(APPLFILES) $(DIR).mk

install: all $(DIRS) $(ROOTADMFILE)

$(DIRS):
	$(INS.dir)

$(ROOTADMAPPL)/%: %
	$(INS.file)

clean:

lint:

include ../../../Makefile.targ
