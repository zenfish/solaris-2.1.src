#
#ident	"@(#)Makefile	1.1	90/01/23 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
#
# include global definitions
include	../Makefile.cmd

SUBDIRS= etc usr.bin usr.sbin

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

.KEEP_STATE:

all install clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(MFLAGS) $(TARGET)

FRC:
