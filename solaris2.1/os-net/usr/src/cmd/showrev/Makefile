#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#

PROG= showrev

SRCS= $(PROG:%=%.sh)

include ../Makefile.cmd

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTPROG)

clean:

lint:

include ../Makefile.targ
