#
# ident	"@(#)Makefile	1.4	90/09/17 SMI"	/* SVr4.0 1.13	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp/lib/class/Makefile
#

LIBRARY	=	liblpcls.a

OBJECTS =	delclass.o	\
		freeclass.o	\
		getclass.o	\
		putclass.o

TXTFILES=	class.mk

include		../../../../lib/Makefile.lib

CPPFLAGS =	-I../../include $(CPPFLAGS.master)

.KEEP_STATE:

all install :	$(TXTFILES) $(LIBS)

strip lint :

include		../../../../lib/Makefile.targ
