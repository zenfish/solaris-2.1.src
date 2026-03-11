#
# ident	"@(#)Makefile	1.3	90/09/14 SMI"	/* SVr4.0 1.13	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp/lib/filters/Makefile
#

LIBRARY	=	liblpflt.a

OBJECTS =	conv.o		\
		delfilter.o	\
		dumpfilters.o	\
		freefilter.o	\
		getfilter.o	\
		filtertable.o	\
		insfilter.o	\
		loadfilters.o	\
		putfilter.o	\
		regex.o		\
		search.o	\
		trash.o

TXTFILES=	filters.mk

include		../../../../lib/Makefile.lib

CPPFLAGS =	-I../../include $(CPPFLAGS.master)

.KEEP_STATE:

all install :	$(TXTFILES) $(LIBS)

strip lint :

include		../../../../lib/Makefile.targ
