#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)cmd.mk	1.3	90/07/25 SMI"	/* SVr4.0 1.2	*/


#		PROPRIETARY NOTICE (Combined)
#
#This source code is unpublished proprietary information
#constituting, or derived under license from AT&T's UNIX(r) System V.
#In addition, portions of such source code were derived from Berkeley
#4.3 BSD under license from the Regents of the University of
#California.
#
#
#
#		Copyright Notice 
#
#Notice of copyright on this source code product does not indicate 
#publication.
#
#	(c) 1986,1987,1988.1989  Sun Microsystems, Inc
#	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
#	          All rights reserved.

#	Makefile for man/whatis/apropos/catman

ROOT =
MDIR= $(ROOT)/usr/share/man
DIR = $(ROOT)/usr/bin
LIBDIR = $(ROOT)/usr/lib

INC = $(ROOT)/usr/include

LDFLAGS = $(LDLIBS)

CFLAGS = -O -I$(INC) 

STRIP = strip

LN = ln

SIZE = size

LIST = man getNAME makewhatis

MAKEFILE = man.mk

MAINS = man getNAME makewhatis

OBJECTS =  man.o getNAME.o

SOURCES =  man.c getNAME.c

ALL:		$(MAINS)

man: man.o
	$(CC) $(CFLAGS)  -o man  man.o $(LDFLAGS)

getNAME: getNAME.o
	$(CC) $(CFLAGS)  -o getNAME  getNAME.o $(LDFLAGS)

makewhatis: makewhatis.sh
	cp makewhatis.sh makewhatis

man.o:	$(INC)/stdio.h $(INC)/ctype.h $(INC)/sys/types.h \
	$(INC)/sys/param.h $(INC)/sgtty.h $(INC)/sys/stat.h \
	$(INC)/signal.h $(INC)/string.h 

getNAME.o:$(INC)/stdio.h $(INC)/string.h 

clean:
	rm -f $(OBJECTS)

clobber:
	rm -f $(OBJECTS) $(MAINS)

all : ALL

install: ALL
	$(INS) -f $(DIR) -m 555 -u root -g bin  man 
	$(INS) -f $(LIBDIR) -m 555 -u root -g bin  getNAME
	$(INS) -f $(LIBDIR) -m 555 -u root -g bin  makewhatis
	rm -f $(DIR)/catman
	$(LN) $(DIR)/man $(DIR)/catman
	rm -f $(DIR)/apropos
	$(LN) $(DIR)/man $(DIR)/apropos
	rm -f $(DIR)/whatis
	$(LN) $(DIR)/man $(DIR)/whatis


size: ALL
	$(SIZE) man getNAME

strip: ALL
	$(STRIP) man getNAME

#	These targets are useful but optional

partslist:
	@echo $(MAKEFILE) $(SOURCES) $(LOCALINCS)  |  tr ' ' '\012'  |  sort

productdir:
	@echo $(DIR) | tr ' ' '\012' | sort

product:
	@echo $(MAINS) |  tr ' ' '\012'  | \
	sed 's;^;$(DIR)/;'

srcaudit:
	@fileaudit $(MAKEFILE) $(LOCALINCS) $(SOURCES) -o $(OBJECTS) $(MAINS)

listing:
	pr man.mk $(SOURCE) | $(LIST)

listmk: 
	pr man.mk | $(LIST)
