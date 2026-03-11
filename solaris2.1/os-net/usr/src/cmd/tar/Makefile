#
#ident	"@(#)Makefile	1.21	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= tar
STATPROG= tar

include ../Makefile.cmd

DFLTD= $(ROOTETC)/default
DIRS= $(DFLTD)

LDLIBS += -lcmd -lintl
# A list of static libraries that use libdl_stubs which fakes the real
# dynamic linker by returning static symbols from the pre-linked libraries.
#
STATICLIBS = -ldl_stubs -lswitch -lnswfiles -lnswnis -lnswnisplus -lnswcompat -lsocket -ltcpip -lstraddr -lnsl
$(STATIC) := LDLIBS += -lcmd -lintl -lc $(STATICLIBS)

CPPFLAGS += -DEUC

ROOTSYMLINK=	$(ROOTPROG)

ETCDFLTPROG = $(PROG:%=$(DFLTD)/%)
$(ETCDFLTPROG) := FILEMODE = $(LIBFILEMODE)
$(ETCDFLTPROG) := OWNER = root
$(ETCDFLTPROG) := GROUP = sys

.KEEP_STATE:

all: $(PROG) $(PROG).dfl $(STATIC) $(PROG).mk

install: all $(DIRS) $(ROOTUSRSBINPROG) $(ETCDFLTPROG) $(ROOTSYMLINK) \
	$(ROOTSTATPROG)
	-$(RM) -r $(ROOTETCPROG)
	-$(SYMLINK) ../usr/sbin/$(PROG) $(ROOTETCPROG)

$(ROOTSYMLINK):
	$(RM) $@; $(SYMLINK) ../sbin/$(PROG) $@

$(DIRS):
	$(INS.dir)

$(DFLTD)/% : %
	$(MV) $(PROG) $(PROG).save
	$(LN) $(PROG).dfl $(PROG)
	$(INS.file)
	$(RM) $(PROG)
	$(MV) $(PROG).save $(PROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
