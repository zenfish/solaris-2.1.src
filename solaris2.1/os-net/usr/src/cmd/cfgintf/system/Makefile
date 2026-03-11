#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/cfgintf/system/Makefile
#


OAMBASE = $(ROOT)/usr/sadm/sysadm
SYSBIN = $(OAMBASE)/menu/machinemgmt/configmgmt/system

# SYSTEM files
SYSFILES = Text.system Help
SYSROOT = $(SYSFILES:%=$(SYSBIN)/%)
$(SYSROOT) := FILEMODE = 0640

include ../../Makefile.cmd

TXTS = system.mk

DIRMODE =	0755

.KEEP_STATE:

all: $(SYSFILES) $(TXTS)

install: all $(SYSBIN) $(SYSROOT)

$(SYSBIN):
	$(INS.dir)

$(SYSBIN)/%: %
	$(INS.file)

clean:

lint:

include ../../Makefile.targ
