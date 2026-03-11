#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/last/Makefile
#

PROG= last
TXTS= $(PROG).mk
UTMPS= wtmp wtmpx
ROOTADM= $(ROOT)/var/adm
ROOTUTMPS= $(UTMPS:%=$(ROOTADM)/%)
SYMSETC= $(UTMPS:%=symlinks_%)
ETCTOVARADM= ../var/adm

include ../Makefile.cmd
LDLIBS += -lintl

$(ROOTUTMPS):= FILEMODE= 664
$(ROOTUTMPS):= OWNER= adm
$(ROOTUTMPS):= GROUP= adm

$(ROOTADM)/%: %
	$(INS.file)

$(UTMPS):
	touch $@

symlinks_% : %
	-$(RM) $(ROOTETC)/$< ; $(SYMLINK) $(ETCTOVARADM)/$< $(ROOTETC)/$<
	$(CH)@-$(CHOWN) adm $(ROOTETC)/$< ; $(CHGRP) adm $(ROOTETC)/$<

.KEEP_STATE:

all: $(PROG) $(TXTS) $(UTMPS)

install: all $(ROOTPROG) $(SYMSETC) $(ROOTUTMPS)

clean:
	$(RM) $(UTMPS)

lint:	lint_PROG

include ../Makefile.targ
