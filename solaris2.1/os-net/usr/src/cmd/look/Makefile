#
#ident	"@(#)Makefile	1.4	92/01/29 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= look
DATADIR= dict
DATA= words

include ../Makefile.cmd

ROOTDATADIR=	$(ROOTSHLIB)/$(DATADIR)
ROOTDATA=	$(DATA:%=$(ROOTDATADIR)/%)
DIRS=		$(ROOTLIB) $(ROOTDATADIR)

FILEMODE=	755

$(ROOTDATADIR)/$(DATA):= FILEMODE=444

.KEEP_STATE:

$(ROOTDATADIR)/% : % $(ROOTDATADIR)
	$(INS.file)

all: $(PROG) $(PROG).mk $(DATA)

install: all $(ROOTPROG) $(DIRS) $(ROOTDATA)

$(DIRS):
	$(INS.dir)

clean:

lint:	lint_PROG

include ../Makefile.targ

