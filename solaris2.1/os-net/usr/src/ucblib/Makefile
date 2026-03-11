#
#ident	"@(#)Makefile	1.2	91/12/04 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# ucblib/Makefile
#
# include global definitions
include ../Makefile.master

SUBDIRS= libdbm libcurses libtermcap libucb librpcsoc ../lib/libbc
BWOSDIRS=

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

.KEEP_STATE:

all install clean clobber: $(SUBDIRS)

bwos: $(BWOSDIRS) $(SUBDIRS)

install_h:

$(BWOSDIRS) $(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

