# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#ident	"@(#)fdformat.mk	1.1	91/12/04 SMI"
#
# cmd/fdformat/fdformat.mk
#

ROOT =
DIR = $(ROOT)/usr/bin
INC = $(ROOT)/usr/include
LDFLAGS = -s
CFLAGS = -O -I$(INC)
INS = install
OBJECTS =  fdformat.o
SOURCES =  fdformat.c

all:	fdformat

fdformat:	$(SOURCES)
	$(CC) $(CFLAGS)  -o fdformat fdformat.c $(LDFLAGS)

clean:
	rm -f $(OBJECTS)

clobber:
	rm -f $(OBJECTS) fdformat


install: all
	$(INS) -f $(DIR)  -m 0555 -u bin -g bin fdformat

