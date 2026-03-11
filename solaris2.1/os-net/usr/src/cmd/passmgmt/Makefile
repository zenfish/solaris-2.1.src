#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/passmgmt/Makefile
#

PROG= 		passmgmt
FILE= 		datemsk
TXTS= 		$(PROG).mk $(FILE)

include ../Makefile.cmd

LDLIBS += 	-lgen -lintl
FILEMODE= 	0500
OWNER= 		root
GROUP= 		sys
RELSBIN=	../sbin
ROOTFILE=	$(ROOTETC)/$(FILE)
ROOTSYMLINK=	$(ROOTBIN)/$(PROG)

# conditional assignment
$(ROOTFILE):=	FILEMODE= $(LIBFILEMODE)

.KEEP_STATE:

all: $(PROG) $(TXTS)

install: all $(ROOTUSRSBINPROG) $(ROOTFILE) $(ROOTSYMLINK)

$(ROOTSYMLINK):
	-$(RM) $@; $(SYMLINK) $(RELSBIN)/$(PROG) $@

clean:

lint:	lint_PROG

include ../Makefile.targ
