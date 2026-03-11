#
# ident	"@(#)Makefile	1.3	90/09/14 SMI"	/* SVr4.0 1.13	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp/lib/bsd/Makefile
#

LIBRARY =	liblpbsd.a

OBJECTS	=	displayq.o	\
		escape.o	\
		fatalmsg.o	\
		findfld.o	\
		gethostnm.o	\
		global.o	\
		log.o		\
		parse.o		\
		psfile.o	\
		rmjob.o		\
		rsendjob.o	\
		sndrcv.o

TXTFILES =	bsd.mk

include		../../../../lib/Makefile.lib

CPPFLAGS =	-I../../include $(CPPFLAGS.master)

.KEEP_STATE:

all install :	$(TXTFILES) $(LIBS)

strip lint :

include		../../../../lib/Makefile.targ
