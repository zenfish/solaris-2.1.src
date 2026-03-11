#
# ident	"@(#)Makefile	1.3	90/09/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/lib/Makefile
#

SUBDIRS =		\
		access	\
		class	\
		filters	\
		forms	\
		lp	\
		lpNet	\
		msgs	\
		oam	\
		bsd	\
		requests\
		secure	\
		systems	\
		printers\
		users

TXTS =		lib.mk libcommon.mk

all :=		TARGET= all
install :=	TARGET= install
clean :=	TARGET= clean
clobber :=	TARGET= clobber
lint :=		TARGET= lint
strip :=	TARGET= strip

.KEEP_STATE:

all install:	$(TXTS) $(SUBDIRS)

clean clobber strip lint:	$(SUBDIRS)

$(SUBDIRS):	FRC
		@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
