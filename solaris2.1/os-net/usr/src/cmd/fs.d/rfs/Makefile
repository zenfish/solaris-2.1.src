#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"	/* 	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/fs.d/rfs/Makefile
#
#  cmd/fs.d/rfs is the directory of all rfs specific commands
#  whose executable reside in $(INSDIR1) and $(INSDIR2).
#

SUBDIRS=	dfmounts dfshares mount share unshare hostrfs

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

.KEEP_STATE:

all install clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
