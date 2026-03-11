#
# ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/devintf/Makefile
#

# include global definitions
include ../Makefile.cmd

# mkdtab removed - it needs EDT lib - which does not exist....
#SUBDIRS = devices groups mkdtab
SUBDIRS = devices groups

TXTS = devintf.mk

all :=		TARGET = all
install :=	TARGET = install
clean :=	TARGET = clean
clobber :=	TARGET = clobber
lint :=		TARGET = lint

.KEEP_STATE:

all: $(TXTS) $(SUBDIRS)

install: all $(SUBDIRS)

clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

include ../Makefile.targ
