#
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/nametoaddr/Makefile
#
# include global definitions
include ../../Makefile.master

SUBDIRS= tcpip straddr switch

all:=		TARGET= all
clean:=		TARGET= clean
clobber:=	TARGET= clobber
install:=	TARGET= install
lint:=		TARGET= lint

.KEEP_STATE:

all clean clobber install lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

# an explicit dependency for the NSE to bootstrap the AT&T makefile
install: nametoaddr.mk

FRC:

