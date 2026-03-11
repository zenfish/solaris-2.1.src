#
#ident	"@(#)Makefile	1.2	91/05/04 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= tset

include ../Makefile.ucbcmd

FILEMODE=	755

LDLIBS +=  -lcurses

ROOTSYMLINK= $(ROOTBIN)/reset

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTBIN) $(ROOTPROG) $(ROOTSYMLINK)

$(ROOTSYMLINK):
	$(RM) $@
	$(SYMLINK) $(PROG) $@

clean:

lint:	lint_PROG

include ../Makefile.ucbtarg
