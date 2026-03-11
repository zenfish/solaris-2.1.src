#
# ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/cmd/bsd/Makefile
#

SUBDIRS =	lpc lpq lpr lprm lptest

TXTS =		bsd.mk

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint
strip:=		TARGET= strip

.KEEP_STATE :

all:		$(TXTS) $(SUBDIRS)

install clean clobber strip lint:	$(SUBDIRS)

$(SUBDIRS):	FRC
		@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
