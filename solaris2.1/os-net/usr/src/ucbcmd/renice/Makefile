#
#ident	"@(#)Makefile	1.5	92/01/13 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= renice

include ../Makefile.ucbcmd

INC1 = $(ROOT)/usr/ucbinclude

FILEMODE=	755

#LDLIBS +=  -L$(ROOT)/usr/ucblib -lucb -lelf
LDLIBS =  -L$(ROOT)/usr/ucblib $(LDLIBS.cmd) -lucb -lelf 

#CPPFLAGS.master += -I$(INC1)
CPPFLAGS = -I$(INC1) $(CPPFLAGS.master)

.KEEP_STATE:

all: $(PROG) $(PROG).mk

$(PROG):	$(PROG).c
	$(SETRUNPATH) $(LINK.c) -o $@ $(PROG).c $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.ucbtarg
