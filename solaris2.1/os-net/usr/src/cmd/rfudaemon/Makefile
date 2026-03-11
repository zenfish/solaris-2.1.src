#
#ident	"@(#)Makefile	1.5	91/11/22 SMI"
#
# Copyright (c) 1989-91 by Sun Microsystems, Inc.
#
# cmd/rfudaemon/Makefile

PROG= rfudaemon

include ../Makefile.cmd

ROOTLIBRFSD= $(ROOT)/usr/lib/rfs
ROOTETCRFSD= $(ROOTETC)/rfs

ROOTLIBRFSPROG= $(PROG:%=$(ROOTLIBRFSD)/%)
ROOTLINKEDPROG= $(PROG:%=$(ROOTETCRFSD)/%)

FILEMODE= 0550

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTLIBRFSPROG) $(ROOTLINKEDPROG)

$(ROOTLIBRFSD)/% : %
	$(INS.file)

$(ROOTLINKEDPROG):
	$(RM) $@; $(SYMLINK) ../../usr/lib/rfs/$(@F) $@

clean:

lint:	lint_PROG

include ../Makefile.targ
