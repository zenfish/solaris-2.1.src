#
#ident	"@(#)Makefile	1.14	92/08/12 SMI"
#
# Copyright (c) 1989-91 by Sun Microsystems, Inc.
#
#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#
# cmd/localedef/chrtbl/Makefile

include ../../Makefile.cmd
include ../Makefile.locale

PROG=	chrtbl
# remove references to NPROG

CTYPE=		$(BUILDDIRS2:%=%/ctype)
CTYPE_DIR=	$(BUILDDIRS2:%=%/LC_CTYPE/ctype)
NUMERIC=	$(BUILDDIRS:%=%/LC_NUMERIC)

ROOTLINK=	$(ROOTBIN)/wchrtbl
ROOTCTYPE=	$(CTYPE_DIR:%=$(ROOTLOCALE)/%)
ROOTNUMERIC=	$(NUMERIC:%=$(ROOTLOCALE)/%)

CLOBBERFILES=	$(CTYPE) $(NUMERIC)

.KEEP_STATE:

all: $(PROG) $(CTYPE) $(NUMERIC)

install: all $(ROOTPROG) $(ROOTLINK) $(ROOTDIRS) $(ROOTDIRS2) \
	$(ROOTCTYPE) $(ROOTNUMERIC)

$(CTYPE): $(PROG) $$(@D) $(CTYPE_DIR) chrtbl.$$(@D).src
	$(RM)	wctype.c $(@D)/LC_CTYPE/ctype
	./$(PROG) chrtbl.$(@D).src
	$(MV)	LC_CTYPE	$(@D)/LC_CTYPE/ctype

$(NUMERIC) : $(PROG) $$(@D) chrtbl.$$(@D).src
	$(RM)	LC_NUMERIC 
	./$(PROG) chrtbl.$(@D).src
	$(MV)	LC_NUMERIC	$(@D)

$(CTYPE_DIR): $(BUILDDIRS2)
	$(RM) -r $(@D)
	-mkdir $(@D)

$(ROOTLINK): $(ROOTPROG)
	$(RM) $@; $(LN) $(ROOTPROG) $@

lint: lint_PROG

clean:

include ../Makefile.target
include ../../Makefile.targ
