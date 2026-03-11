#
#ident	"@(#)Makefile	1.3	91/05/02 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= stty

PROGSRC= stty.c sttyparse.c sttytable.c

include ../Makefile.ucbcmd

LDLIBS += -lintl

FILEMODE=	755

.KEEP_STATE:

all: $(PROG) $(PROG).mk

$(PROG):	$(PROGSRC)
		$(LINK.c) $(PROGSRC) -o $@ $(LDLIBS)
		$(POST_PROCESS)

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.ucbtarg
