#
#ident	"@(#)Makefile	1.13	92/08/12 SMI"	/* SVr4.0 1.1	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#
#	cmd/src/localdef/colltbl/Makefile

include  ../../Makefile.cmd
include ../Makefile.locale

COLLATE=	$(BUILDDIRS:%=%/coll.so)
COLLATE_DIR=	$(BUILDDIRS:%=%/LC_COLLATE/coll.so)
ROOTCOLLATE=	$(COLLATE_DIR:%=$(ROOTLOCALE)/%)

PROG=	colltbl
# anything related to NPROG should be removed

OBJS=	colltbl.o collfcns.o diag.o parse.o lex.o utils.o source.o
SRCS=	$(OBJS:%.o=%.c)

LDLIBS += -ly

CLEANFILES=	$(OBJS)  parse.c 
CLOBBERFILES=	$(COLLATE_DIR)


.KEEP_STATE:


all:	$(PROG) $(PROG).mk $(COLLATE)

#install: all $(ROOTPROG) $(ROOTLOCALE) $(ROOTDIRS) $(ROOTCOLLATE)
install: all $(ROOTPROG) $(ROOTLOCALE) $(ROOTDIRS) $(ROOTDIRS2) $(ROOTCOLLATE)

$(COLLATE):  $$(@D) $(COLLATE_DIR) colltbl.$$(@D).c
	$(LINK.c) -o coll.so	-K pic -G colltbl.$(@D).c
	$(MV) coll.so	$(@D)/LC_COLLATE

$(COLLATE_DIR): $(BUILDDIRS)
	$(RM) -r $(@D)
	-mkdir $(@D)

$(PROG): $(OBJS)
	$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)


lint: lint_SRCS

clean:
	-$(RM) $(CLEANFILES)

include ../Makefile.target
include ../../Makefile.targ

parse.c:	parse.y
	$(YACC.y) -d parse.y
	$(MV) y.tab.c parse.c

