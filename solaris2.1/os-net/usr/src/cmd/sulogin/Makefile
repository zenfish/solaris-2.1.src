#
#ident	"@(#)Makefile	1.12	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= sulogin

include ../Makefile.cmd

# A list of static libraries that use libdl_stubs which fakes the real
# dynamic linker by returning static symbols from the pre-linked libraries.
#
STATICLIBS = -ldl_stubs -lswitch -lnswfiles -lnswnis -lnswnisplus -lnswcompat -lsocket -ltcpip -lstraddr -lnsl 
CFLAGS += -DSECURITY -dn
LDLIBS += -lcmd -lcrypt_i -lc2 -lsocket -lnsl -lintl -lc $(STATICLIBS)
FILEMODE = 04555
OWNER = root
GROUP = bin

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTSBINPROG)
	$(RM) $(ROOTETCPROG)
	$(SYMLINK) ../sbin/$(PROG) $(ROOTETCPROG)


clean:

lint:	lint_PROG

include ../Makefile.targ
