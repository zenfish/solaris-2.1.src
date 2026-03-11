#
#ident	"@(#)Makefile	1.3	90/11/01 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= pagesize

include ../Makefile.ucbcmd

INC1 = $(ROOT)/usr/ucbinclude

FILEMODE=	755

LDLIBS +=  -L$(ROOT)/usr/ucblib -lucb -lelf

CPPFLAGS.master += -I$(INC1)

.KEEP_STATE:

all: $(PROG) $(PROG).mk

$(PROG):	$(PROG).c
	$(SETRUNPATH) $(LINK.c) -o $@ $(PROG).c $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.ucbtarg
