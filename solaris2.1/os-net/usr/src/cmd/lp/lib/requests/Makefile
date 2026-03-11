#
# ident	"@(#)Makefile	1.3	90/09/14 SMI"	/* SVr4.0 1.13	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp/lib/requests/Makefile
#

LIBRARY	=	liblpreq.a

OBJECTS =	anyrequests.o	\
		freerequest.o	\
		getrequest.o	\
		r_head.o	\
		putrequest.o

TXTFILES=	requests.mk

include		../../../../lib/Makefile.lib

CPPFLAGS =	-I../../include $(CPPFLAGS.master)

.KEEP_STATE:

all install :	$(TXTFILES) $(LIBS)

strip lint :

include		../../../../lib/Makefile.targ
