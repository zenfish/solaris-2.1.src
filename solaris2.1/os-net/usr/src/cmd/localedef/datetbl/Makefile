#
#ident	"@(#)Makefile	1.8	92/08/12 SMI"	/* SVr4.0 1.1	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#
# cmd/localedef/datetbl/Makefile

include ../../Makefile.cmd
include ../Makefile.locale

DATETBL=	$(BUILDDIRS:%=%/LC_TIME)
ROOTDATETBL=	$(DATETBL:%=$(ROOTLOCALE)/%)

CLOBBERFILES=	$(DATETBL)

.KEEP_STATE:

all: datetbl.mk $(DATETBL)

#install: all $(ROOTLINK) $(ROOTLOCALE) $(ROOTDIRS) $(ROOTDATETBL)
install: all $(ROOTLINK) $(ROOTLOCALE) $(ROOTDIRS) $(ROOTDIRS2) $(ROOTDATETBL)

$(DATETBL): $$(@D) datetbl.$$(@D).src
	$(RM) $@; cp datetbl.$(@D).src $@

clean:

include ../Makefile.target
include ../../Makefile.targ
