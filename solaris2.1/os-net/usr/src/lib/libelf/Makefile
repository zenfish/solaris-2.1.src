#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/sgs/libelf/Makefile
#

include		../../Makefile.master

SUBDIRS=	$(MACH)

all:=		TARGET=	all
install:=	TARGET=	install
clean:=		TARGET=	clean
clobber:=	TARGET=	clobber
lint:=		TARGET=	lint

.KEEP_STATE:

all clean clobber install lint: \
		$(SUBDIRS)

$(SUBDIRS):	FRC
		@cd $@; pwd; $(MAKE) $(TARGET)

links:
		-$(RM) $(MACH)
		$(SYMLINK) `mach` $(MACH)

FRC:
