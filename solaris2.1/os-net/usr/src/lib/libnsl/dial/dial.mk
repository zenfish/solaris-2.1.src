#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)dial.mk	1.4	92/07/14 SMI"	/* SVr4.0 1.6	*/
#
# ***************************************************************
# *	Copyright (c) 1984 AT&T Technologies, Inc.		*
# *                 All Rights Reserved				*
# *	THIS IS UNPUBLISHED PROPRIETARY SOURCE			*
# *	CODE OF AT&T TECHNOLOGIES, INC.				*
# *	The copyright notice above does not			*
# *	evidence any actual or intended				*
# *	publication of such source code.			*
# ***************************************************************
#
# Makefile for user level dial library function

LINT	= $(PFX)lint
STRIP	= strip
SIZE	= size
CFLAGS	= -I $(INC) -O 

HDRS	= parms.h sysfiles.h uucp.h

LIBOBJS=../dial.o

OBJS =	dial.o
DIALOBJS = callers.o conn.o \
	dkbreak.o dkdial.o dkerr.o dkminor.o dtnamer.o \
	getargs.o interface.o line.o \
	stoa.o strecpy.o strsave.o sysfiles.o ulockf.o uucpdefs.o

SRCS = $(OBJS:.o=.c)

all: $(OBJS)
	cp $(OBJS) ../

dial.o:	dk.h uucp.h sysexits.h $(DIALOBJS)

sysfiles.c:	sysfiles.h

uucp.h:	parms.h
 
lint:
	$(LINT) -I $(INC) $(SRCS)

clean:
	rm -f $(OBJS)
	rm -f $(DIALOBJS)

clobber: clean
	rm -f $(LIBOBJS)

strip:	all
	$(STRIP) $(LIBOBJS)

size:	all
	$(SIZE) $(LIBOBJS)
