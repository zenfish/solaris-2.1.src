#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/devices/partition/Makefile
#

include ../../../Makefile.cmd

# text files installed - no building needed.
APPLFILES = Help part.menu Form.disk Text.parterr Form.part \
	Text.part Text.warn Text.partok
DIR = partition
ROOTADMAPPL = $(ROOT)/usr/sadm/sysadm/menu/devices/$(DIR)
ROOTADMFILE = $(APPLFILES:%=$(ROOTADMAPPL)/%)

# shell scripts - built and installed.
SHFILES = part
ROOTSHBIN = $(ROOT)/usr/sadm/sysadm/bin
ROOTSHFILES = $(SHFILES:%=$(ROOTSHBIN)/%)
CLOBBERFILES = $(SHFILES)

TXTS = $(DIR).mk Prototype

# install directories.
DIRS = $(ROOTADMAPPL) $(ROOTSHBIN)

$(ROOTADMFILE) := FILEMODE =	0644
$(ROOTSHFILES) := FILEMODE =	0555 
DIRMODE =	0755

.KEEP_STATE:

all: $(APPLFILES) $(SHFILES) $(TXTS)

install: all $(DIRS) $(ROOTADMFILE) $(ROOTSHFILES)

$(DIRS):
	$(INS.dir)

$(ROOTADMAPPL)/% $(ROOTSHBIN)/%: %
	$(INS.file)

clean:

lint:

include ../../../Makefile.targ
