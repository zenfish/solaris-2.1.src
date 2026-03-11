#
#ident	"@(#)Makefile	1.17	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

# build two versions, dynamic and static
PROG= su
STATPROG= su

# install rule for static version
# deliberately ahead of a similar rule in ../Makefile.cmd
#
ROOT= /proto
$(ROOT)/sbin/%: %.static
	$(INS.rename)

include ../Makefile.cmd

DFLTD= $(ROOTETC)/default

ETCDFLTPROG = $(PROG:%=$(DFLTD)/%)

LDLIBS += -lcrypt_i -lcmd -lc2 -lintl $(STATICLIBS)
FILEMODE= 04555
OWNER= root
GROUP= sys
CLOBBERFILES= $(STATIC)

# conditional assignment for the static version
#
# A list of static libraries that use libdl_stubs which fakes the real
# dynamic linker by returning static symbols from the pre-linked libraries.
#
$(STATIC) := STATICLIBS = -lc -ldl_stubs -lswitch -lnswfiles -lnswnis \
	-lnswnisplus -lnswcompat -lsocket -ltcpip -lstraddr -lnsl

$(ETCDFLTPROG) := FILEMODE = $(LIBFILEMODE)

# install rule for the default file
$(DFLTD)/%: %.dfl
	$(INS.rename)

.KEEP_STATE:

all: $(PROG) $(STATIC) $(PROG).dfl $(PROG).mk

install: all $(ROOTSBINPROG) $(ROOTPROG) $(ETCDFLTPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
