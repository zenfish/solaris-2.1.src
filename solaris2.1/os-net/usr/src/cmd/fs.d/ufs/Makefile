#
#ident	"@(#)Makefile	1.9	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
#  /usr/src/cmd/lib/fs/ufs is the directory of all ufs specific commands
#  whose executable reside in $(INSDIR1) and $(INSDIR2).
#

SUBDIRS=	clri df edquota ff fsck fsdb fsirand fstyp labelit lockfs \
		mkfs mount ncheck newfs quot quota quotacheck quotaon \
		repquota tunefs ufsdump ufsrestore volcopy
TXTS=		ufs.mk

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

.KEEP_STATE:

all:	$(SUBDIRS) $(TXTS)

install clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(MFLAGS) $(TARGET)

FRC:
