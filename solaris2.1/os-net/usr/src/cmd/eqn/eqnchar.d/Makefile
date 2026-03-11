#
# ident	"@(#)Makefile	1.2	91/05/04 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/bnu/Makefile
#

include			../../Makefile.cmd

FILES =			eqnchar iso ascii greek

ROOTSHPUB =		$(ROOTSHLIB)/pub

ROOTSHPUBFILES =	$(FILES:%=$(ROOTSHPUB)/%)

TXTS =			eqnchar.mk

FILEMODE =		644

.KEEP_STATE :

all :			$(FILES) $(TXTS)

install :		$(ROOTSHPUB) $(ROOTSHPUBFILES)

clean clobber strip lint:

$(ROOTSHPUB) :
			$(INS.dir)

$(ROOTSHPUB)/% :	%
			$(INS.file)
