#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/libmalloc/Makefile
#
LIBRARY= libmalloc.a

OBJECTS= malloc.o

# include library definitions
include ../Makefile.lib

ROOTLIBDIR= $(ROOT)/usr/ccs/lib

.KEEP_STATE:

all: $(TXTS) $(LIBS) # $(PLIB) later

install: $(ROOTLIBS) # $(ROOTPLIB) later

# include library targets
include ../Makefile.targ
