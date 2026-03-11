#
# ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# Makefile for cmd/expand
#

PROG =		expand  unexpand

include		../Makefile.cmd

SRCS=		$(PROG:=.c)

TXTS =		expand.mk

.KEEP_STATE :

all:		$(PROG) $(TXTS)

install :	all $(ROOTPROG)

clean :

lint:		lint_SRCS

include		../Makefile.targ
