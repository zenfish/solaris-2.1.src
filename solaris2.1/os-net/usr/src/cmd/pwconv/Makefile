#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/pwconv/Makefile
#

PROG=           pwconv
TXTS=           $(PROG).mk 

include ../Makefile.cmd
TEXT_DOMAIN= SYS_ADMIN

LDLIBS += -lintl
FILEMODE=       0500
OWNER=          root
GROUP=          sys
RELSBIN=        ../sbin

.KEEP_STATE:

all: $(PROG) $(TXTS)

install: all $(ROOTUSRSBINPROG) $(ROOTPROG)

$(ROOTPROG):
	-$(RM) $@; $(SYMLINK) ../sbin/$(PROG) $@

clean:

lint:   lint_PROG
 
include ../Makefile.targ
