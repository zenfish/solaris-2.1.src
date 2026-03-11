#
# ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# Makefile for cmd/which
#

PROG =		which

include		../Makefile.cmd

TXTS =		which.mk

# C shell build rule
.csh:
	$(RM) $@
	cat $< > $@
	chmod +x $@

.SUFFIXES: .csh

.KEEP_STATE :

all:		$(PROG) $(TXTS)

install :	all $(ROOTPROG)

clean lint:

include		../Makefile.targ
