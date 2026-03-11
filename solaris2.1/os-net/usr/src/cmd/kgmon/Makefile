#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

PROG= kgmon

include ../Makefile.cmd

CPPFLAGS += -DGPROF
LDLIBS += -lkvm -lelf
FILEMODE= 04555
OWNER= root
GROUP= sys

.KEEP_STATE:

all: $(PROG)

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
