#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= vipw

include ../Makefile.ucbcmd

INC1 = $(ROOT)/usr/ucbinclude

#LDLIBS +=  -L$(ROOT)/usr/ucblib -lucb -lelf
LDLIBS =  -L$(ROOT)/usr/ucblib $(LDLIB.cmd) -lucb -lelf 
 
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
