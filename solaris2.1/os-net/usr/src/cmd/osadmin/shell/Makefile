#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/osadmin/shell/Makefile
#

include ../../Makefile.cmd
include ../Makefile.include

#SHFILES = admerr agefile diskumount drivename labelfsname samedev
SHFILES = agefile
ROOTSHFILES = $(SHFILES:%=$(ROOTLIB)/%)
TXTS = shell.mk
CLOBBERFILES = "Nothing to clobber"

.KEEP_STATE:

all: $(SHFILES) $(TXTS)

install: all $(ROOTLIB) $(ROOTSHFILES)

$(ROOTLIB):
	$(INS.dir)

clean:

lint:

include ../../Makefile.targ
