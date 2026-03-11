#
# ident	"@(#)Makefile	1.4	90/10/01 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/troff/Makefile
#

SUBDIRS =	nroff.d troff.d

TXTS =		troff.mk

all :=		TARGET = all
install :=	TARGET = install
clean :=	TARGET = clean
clobber :=	TARGET = clobber
lint :=		TARGET = lint
strip :=	TARGET = strip

.KEEP_STATE :

all :		$(TXTS) $(SUBDIRS)

install clean clobber lint strip :	$(SUBDIRS)

$(SUBDIRS) :	FRC
		@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
