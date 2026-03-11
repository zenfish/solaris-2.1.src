#
# ident	"@(#)Makefile	1.3	90/09/14 SMI"	/* SVr4.0 1.13	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp/lib/forms/Makefile
#

LIBRARY	=	liblpfrm.a

OBJECTS	=	delform.o	\
		f_head.o	\
		freeform.o	\
		getform.o	\
		putform.o	\
		rdform.o	\
		wrform.o

TXTFILES=	forms.mk

include		../../../../lib/Makefile.lib

CPPFLAGS =	-I../../include $(CPPFLAGS.master)

.KEEP_STATE:

all install :	$(TXTFILES) $(LIBS)

strip lint :

include		../../../../lib/Makefile.targ
