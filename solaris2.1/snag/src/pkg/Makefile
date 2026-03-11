#
#ident	"@(#)Makefile	1.4	92/06/17 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# pkg/Makefile
#
# include global definitions
include ../Makefile.master

SUBDIRS= apps framework

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

.KEEP_STATE:

all install clean clobber lint: $(SUBDIRS)

install_h:

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
