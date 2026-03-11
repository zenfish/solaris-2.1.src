#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# src/cmd/crash/Makefile
#
# builds occur in kernel-architecture subdirectories using Makefile.com
# in this directory.
#

SUBDIRS=	sun4c sun4m sun4 sun4d sun4e

# conditional assignments
install :=	TARGET= install
clean :=	TARGET= clean
clobber :=	TARGET= clobber
lint :=		TARGET= lint
test :=		TARGET= test

include ../Makefile.cmd

.KEEP_STATE:

all install clean clobber lint test: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
