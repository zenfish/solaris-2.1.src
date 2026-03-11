#
#ident	"@(#)Makefile	1.10	92/08/12 SMI"
#
# Copyright (c) 1990-91 by Sun Microsystems, Inc.
#
#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#
# cmd/localedef/montbl/Makefile

include ../../Makefile.cmd
include ../Makefile.locale

MONTBL=		$(BUILDDIRS:%=%/LC_MONETARY)
ROOTMONTBL=	$(MONTBL:%=$(ROOTLOCALE)/%)

PROG=	montbl
# remove references to NPROG

CLOBBERFILES=	$(MONTBL)

.KEEP_STATE:

all: $(PROG) $(MONTBL)

install: all $(ROOTPROG) $(ROOTLOCALE) $(ROOTDIRS) $(ROOTDIRS2) $(ROOTMONTBL)

$(MONTBL): $(PROG) $$(@D) montbl.$$(@D).src
	$(RM) $@
	./$(PROG) montbl.$(@D).src
	$(MV) LC_MONETARY	$(@D)

lint: lint_PROG

clean:

include ../Makefile.target
include ../../Makefile.targ
