#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)help.mk	6.1"
#ident	"@(#)sccs:help.d/help.mk	6.7"
#
#

ROOT	= 
OWN	= bin
GRP	= bin
CCSLIB	= $(ROOT)/usr/ccs/lib
HELPLIB = $(CCSLIB)/help

FILES1 = ad bd cb cm cmds co de default
FILES2 = ge he prs rc un ut vc

all: ${FILES1} ${FILES2}

install: all
	-if [ ! -d $(HELPLIB) ]; then mkdir $(HELPLIB); fi
	-chmod 775 $(HELPLIB)
	-cd $(HELPLIB); rm -f $(FILES2) $(FILES2)
	-cp $(FILES1) $(FILES2) $(HELPLIB)
	-cd $(HELPLIB); chmod 664 $(FILES1)	$(FILES2)
	-cd $(HELPLIB); chgrp $(GRP) $(FILES1) $(FILES2) .
	-cd $(HELPLIB); $(CH)chown $(OWN) $(FILES1) $(FILES2) .

clean:

clobber:
