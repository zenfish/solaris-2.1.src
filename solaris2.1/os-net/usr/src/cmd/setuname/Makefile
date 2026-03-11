#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/setuname/Makefile
#

PROG= 		setuname
TXTS= 		$(PROG).mk

include ../Makefile.cmd

# Must include -lkvm since the program uses kvm_nlist and
# kvm_read/kvm_write on the running kernel
#
LIBELF=		-lelf
LIBKVM=		-lkvm
LDLIBS +=	$(LIBELF) $(LIBKVM) 

.KEEP_STATE:

all: $(PROG) $(TXTS)

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
