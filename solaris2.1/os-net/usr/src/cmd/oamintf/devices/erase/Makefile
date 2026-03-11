#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/devices/erase/Makefile
#

include ../../../Makefile.cmd

# text files installed - no building needed.
APPLFILES = Help Menu.erase Form.erase Text.erase2 Text.erase \
	Text.eraserr
DIR = erase
ROOTADMAPPL = $(ROOT)/usr/sadm/sysadm/menu/devices/$(DIR)
ROOTADMFILE = $(APPLFILES:%=$(ROOTADMAPPL)/%)

# shell scripts - built and installed.
SHFILES = floperase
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
