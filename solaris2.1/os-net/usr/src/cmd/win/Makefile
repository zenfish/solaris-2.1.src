#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

FILES =	fbtab svdtab

include ../Makefile.cmd

OWNER =		root
GROUP =		sys
FILEMODE = 	644

ETCFILES =	$(FILES:%=$(ROOTETC)/%)

.KEEP_STATE:

all:		$(FILES)

install:	$(ETCFILES)

clobber clean lint:
