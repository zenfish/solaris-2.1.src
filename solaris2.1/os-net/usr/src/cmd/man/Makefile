#
#ident	"@(#)Makefile	1.1	91/02/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/man/Makefile

SUBDIRS = src

all :=		TARGET= all
install :=	TARGET= install
clean :=	TARGET= clean
clobber :=	TARGET= clobber
lint :=		TARGET= lint

.KEEP_STATE:

all install clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
