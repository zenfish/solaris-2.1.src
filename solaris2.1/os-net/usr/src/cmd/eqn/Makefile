#
# ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/eqn/Makefile
#

SUBDIRS =	eqnchar.d neqn.d eqn.d

TXTS =		eqn.mk

all :=		TARGET= all
install :=	TARGET= install
clean :=	TARGET= clean
clobber :=	TARGET= clobber
lint :=		TARGET= lint
strip :=	TARGET= strip

.KEEP_STATE :

all :		$(TXTS) $(SUBDIRS)

install clean clobber lint strip :	$(SUBDIRS)

$(SUBDIRS) :	FRC
		@cd $@; pwd; $(MAKE) $(TARGET)

FRC :
