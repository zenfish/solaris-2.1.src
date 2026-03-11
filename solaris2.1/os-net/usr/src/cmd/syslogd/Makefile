#
#ident	"@(#)Makefile	1.8	92/07/14 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# cmd/syslogd/Makefile
#

PROG= 		syslogd
ROTATESCRIPT=	newsyslog
CONFIGFILE=	syslog.conf
TXTS= 		$(PROG).mk syslog.conf
PRODUCT=	$(PROG) $(ROTATESCRIPT)

SRCS=		$(PROG:%=%.c)

include ../Makefile.cmd

$(PROG) 	:= LDLIBS += -lnsl

OWNER=		root
GROUP=		sys

ROOTETCCONFIG=	$(CONFIGFILE:%=$(ROOTETC)/%)
ROOTLIBROTATE=	$(ROTATESCRIPT:%=$(ROOTLIB)/%)

$(ROOTUSRSBINPROG) 	:= FILEMODE = 0744
$(ROOTUSRLIBROTATE)	:= FILEMODE = 0744
$(ROOTETCCONFIG)	:= FILEMODE = 0644

.KEEP_STATE:

all: $(PRODUCT) $(CONFIGFILE) $(TXTS)

install: 	all $(ROOTUSRSBINPROG) $(ROOTETCCONFIG) $(ROOTLIBROTATE)

clean:

lint:	lint_PROG

include ../Makefile.targ
