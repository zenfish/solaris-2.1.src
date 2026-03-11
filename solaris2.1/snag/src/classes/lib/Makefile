#
#ident	"@(#)Makefile	1.3	92/06/18 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# classes/lib/Makefile
#
# include global definitions
include ../Makefile.classes

SUBDIRS=	libadmutil libadmdb libadmusr

ROOTINC=	$(ROOT)/usr/include
ROOTINCADMIN=	$(ROOTINC)/admin

all:=	TARGET= all
install:=	TARGET= install
install_h:=	TARGET= install_h
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

.KEEP_STATE:

all install clean clobber: $(SUBDIRS)

install_h:	$(ROOTINCADMIN) $(SUBDIRS)

$(ROOTINCADMIN):
	$(INS.dir)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
