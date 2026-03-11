#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)proc.mk	1.2	89/12/20 SMI"	/* SVr4.0 1.1	*/

LIBRARY = libproc.a
HEADER1=../filecab/inc
INCLUDE = -I$(HEADER1)
AR=		ar
CFLAGS= 	-O



$(LIBRARY):	\
		$(LIBRARY)(suspend.o)

$(LIBRARY)(suspend.o):	suspend.c $(HEADER1)/wish.h

.c.a:
	$(CC) -c $(CFLAGS)  $(INCLUDE) $<
	$(AR) rv $@ $*.o
	rm -f $*.o


###### Standard makefile targets #######

all:		$(LIBRARY)

install:	all

clean:
		rm -f *.o

clobber:	clean
		rm -f $(LIBRARY)

.PRECIOUS:	$(LIBRARY)
