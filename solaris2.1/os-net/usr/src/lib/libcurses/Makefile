#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/libcurses/Makefile
#
# include global definitions
include ../../Makefile.master

SUBDIRS= screen		# demo . . . later

all:=		TARGET= all
clean:=		TARGET= clean
clobber:=	TARGET= clobber
install:=	TARGET= install
lint:=		TARGET= lint

.KEEP_STATE:

all clean clobber install lint: $(SUBDIRS)

install_h:
	@cd screen; pwd; $(MAKE) $@

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

# an explicit dependency for the NSE to bootstrap the AT&T makefile
all: libcurses.mk

FRC:

