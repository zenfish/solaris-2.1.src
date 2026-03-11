#
# ident	"@(#)Makefile	1.3	90/09/14 SMI"	/* SVr4.0 1.13	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp/lib/printers/Makefile
#

LIBRARY	=	liblpprt.a

OBJECTS =	chkprinter.o	\
		default.o	\
		delprinter.o	\
		freeprinter.o	\
		getprinter.o	\
		p_head.o	\
		okprinter.o	\
		printwheels.o	\
		putprinter.o

TXTFILES=	printers.mk

include		../../../../lib/Makefile.lib

CPPFLAGS =	-I../../include $(CPPFLAGS.master)

.KEEP_STATE:

all install :		$(TXTFILES) $(LIBS)

strip lint :

include		../../../../lib/Makefile.targ
