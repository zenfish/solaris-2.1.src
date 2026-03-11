#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/netsel.adm/bin/Makefile
#

include ../../Makefile.cmd

ROOTBIN = $(ROOT)/usr/sadm/sysadm/bin

# Compiled shell scripts.
SHFILES = chgnetconf nslist
ROOTSHFILES = $(SHFILES:%=$(ROOTBIN)/%)
$(ROOTSHFILES) := FILEMODE = 0755
CLOBBERFILES = "Nothing to clobber"

.KEEP_STATE:

all: $(SHFILES) 

install: all $(ROOTBIN) $(ROOTSHFILES) 

$(ROOTBIN):
	$(INS.dir)

$(ROOTBIN)/%: %
	$(INS.file)

clean:

lint:

include ../../Makefile.targ
