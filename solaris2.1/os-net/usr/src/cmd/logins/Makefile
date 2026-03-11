#
#ident	"@(#)Makefile	1.8	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/logins/Makefile
#

PROG= 	logins
PKGINFO= pkginfo
TXTS= 	$(PROG).mk $(PKGINFO)

include ../Makefile.cmd
TEXT_DOMAIN= SYS_ADMIN

LDLIBS += -lc2 -lintl

FILEMODE= 0750

.KEEP_STATE:

all: $(PROG) $(TXTS)

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
