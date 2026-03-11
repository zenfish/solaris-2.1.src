#
#ident	"@(#)Makefile	1.3	91/06/07 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/face/src/Makefile

# include global definitions
include ../../../Makefile.master

#
#	Subdirectory oam not made to suppress sysadm installation.
#
SUBDIRS = proc filecab vinstall xx
TXTS = src.mk

all :=          TARGET = all
install :=      TARGET = install
clean :=        TARGET = clean
clobber :=      TARGET = clobber
lint :=         TARGET = lint

.KEEP_STATE:

all: $(TXTS) $(SUBDIRS)

install: $(SUBDIRS)

clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
