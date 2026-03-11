#
#ident	"@(#)Makefile 1.14 92/06/17 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# cmd/Makefile
#
# include global definitions
include ../Makefile.master

SUBDIRS= admind admsec apm \
	ttyhstmgr wsh admintool showrev 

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
