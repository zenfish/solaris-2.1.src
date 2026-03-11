#
# ident	"@(#)Makefile	1.3	90/10/03 SMI"	/* SVr4.0 1.13	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp/cmd/lpsched/lpNet/svChild/Makefile
#

include		../../../../Makefile.lp

LIBRARY =	svChild.a

OBJECTS =	svChild.o  getjobfiles.o

include		../../../../../../lib/Makefile.lib

LPNETINC=	../include
CPPFLAGS =	-I$(LPNETINC) -I$(LPINC) $(DEBUG) $(CPPFLAGS.master)

.KEEP_STATE:

all install :	$(TXTS) $(LIBRARY)

strip lint :

include		../../../../../../lib/Makefile.targ
