#
#ident	"@(#)Makefile	1.7	92/08/12 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG=	rfsetup

include ../Makefile.cmd

CPPFLAGS += -DLOGGING
LDFLAGS += 
LDLIBS += -lns -lnsl

NETD= $(ROOT)/usr/net
SERVERD= $(NETD)/servers
NETRFSD= $(SERVERD)/rfs
DIRS= $(NETD) $(SERVERD) $(NETRFSD)

NETRFSPROG= $(PROG:%=$(NETRFSD)/%)

$(NETRFSPROG) := FILEMODE= 04550
$(NETRFSPROG) := OWNER= root
$(NETRFSPROG) := GROUP= adm

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(DIRS) $(NETRFSPROG)

$(NETRFSD)/% : %
	$(INS.file)

$(DIRS):
	$(INS.dir)

clean:

lint:
	lint_PROG

include ../Makefile.targ
