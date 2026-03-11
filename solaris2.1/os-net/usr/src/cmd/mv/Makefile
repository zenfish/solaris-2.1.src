#
#ident	"@(#)Makefile	1.6	91/05/02 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= mv
STATPROG= mv
CPFILE= cp
LNFILE= ln
CLOBBERFILES = $(CPFILE) $(LNFILE)

include ../Makefile.cmd

LDLIBS += -lintl

.KEEP_STATE:

all: $(PROG) $(CPFILE) $(LNFILE) $(STATIC) $(PROG).mk

$(CPFILE):	$(PROG)
		@$(RM) $(CPFILE); $(LN) $(PROG) $(CPFILE)

$(LNFILE):	$(PROG)
		@$(RM) $(LNFILE); $(LN) $(PROG) $(LNFILE)

install: all $(ROOTPROG) $(ROOTSTATPROG)
	$(RM) $(ROOTBIN)/$(CPFILE)
	$(RM) $(ROOTBIN)/$(LNFILE)
	$(LN) $(ROOTBIN)/$(PROG) $(ROOTBIN)/$(CPFILE)
	$(LN) $(ROOTBIN)/$(PROG) $(ROOTBIN)/$(LNFILE)

clean:

lint:	lint_PROG

include ../Makefile.targ
