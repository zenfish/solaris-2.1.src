#
#ident	"@(#)Makefile	1.22	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# Makefile for system source
#
# include global definitions
include Makefile.master
#
# the Targetdirs file is the AT&T target.dirs file in a makefile format.
# it defines TARGETDIRS and ROOTDIRS.
include Targetdirs

SUBDIRS=	uts lib stand cmd devices ucblib ucbcmd

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber

.KEEP_STATE:

all install: sgs $(SUBDIRS)

clean clobber: $(SUBDIRS)

# for a complete build from scratch
crankturn: sgs uts
	@cd lib; pwd; $(MAKE) install
	@cd stand; $(MAKE) all
	@cd cmd; pwd; $(MAKE) all
	@cd ucblib; pwd; $(MAKE) install
	@cd ucbcmd; pwd; $(MAKE) all

#
# target for building a proto area for reference via the ROOT macro
#
protolibs: rootlibs ucblibs

# build all ucb libraries
#
ucblibs:
	@cd ucblib; pwd; $(MAKE) install

# Base subset of rootproto, excluding ucb libraries
#
rootlibs: sgs
	@cd lib; pwd; $(MAKE) install

# create target-variant symlinks
links:
	@cd uts; pwd; $(MAKE) links
	@cd lib/libc; pwd; $(MAKE) links

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

sgs: rootdirs sysheaders userheaders libheaders cmdheaders ucbheaders

# /var/mail/:saved is a special case because of the colon in the name.
#
rootdirs: $(ROOTDIRS)
	$(INS) -d -m 775 $(ROOT)/var/mail/:saved
	$(CH)$(CHOWN) root $(ROOT)/var/mail/:saved
	$(CH)$(CHGRP) mail $(ROOT)/var/mail/:saved

$(ROOTDIRS):
	$(INS.dir)

userheaders: FRC
	@cd head; pwd; $(MAKE) install_h

cmdheaders: FRC
	@cd cmd; pwd; $(MAKE) install_h

libheaders: FRC
	@cd lib; pwd; $(MAKE) install_h

sysheaders: FRC
	@cd uts; pwd; $(MAKE) install_h

ucbheaders: FRC
	@cd ucbhead; pwd; $(MAKE) install_h

FRC:
