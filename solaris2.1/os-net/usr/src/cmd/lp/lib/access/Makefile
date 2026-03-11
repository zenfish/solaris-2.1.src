#
# ident	"@(#)Makefile	1.4	90/09/24 SMI"	/* SVr4.0 1.13	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp/lib/access/Makefile
#

LIBRARY	=	liblpacc.a

OBJECTS =	allowed.o	\
		bang.o		\
		change.o	\
		dumpaccess.o	\
		files.o		\
		loadaccess.o

include		../../../../lib/Makefile.lib

CPPFLAGS =	-I../../include $(CPPFLAGS.master)

TXTFILES =	access.mk

.KEEP_STATE :

all install :	$(TXTFILES) $(LIBS)

strip lint :

include		../../../../lib/Makefile.targ
