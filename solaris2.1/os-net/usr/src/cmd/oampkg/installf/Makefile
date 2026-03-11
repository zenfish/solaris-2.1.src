#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oampkg/installf/Makefile
#
INSTALLF=	installf
REMOVEF=	removef
TXTS=		$(INSTALLF).mk

PROG=		$(INSTALLF)
LINK=		$(REMOVEF)
PRODUCT=	$(PROG) $(LINK)

OBJECTS=	main.o installf.o removef.o dofinal.o
SRCS=		$(OBJECTS:.o=.c)

include ../../Makefile.cmd
TEXT_DOMAIN= SYS_ADMIN

GENERAL=	../hdrs
CPPFLAGS=	-I$(GENERAL) $(CPPFLAGS.master)
LIBINST=	../libinst/libinst.a
LIBPKG=		-lpkg
LIBADM=		-ladm
LDLIBS=		$(LDLIBS.cmd) $(LIBINST) $(LIBPKG) $(LIBADM)  -lintl

FILEMODE=	0500
OWNER=		root
GROUP=		sys
CLOBBERFILES=	$(LINK)
ROOTUSRSBINLINK=$(LINK:%=$(ROOTUSRSBIN)/%)

$(REMOVEF) :=	LINKTO = $(INSTALLF)

.KEEP_STATE:

all: 		$(PRODUCT) $(TXTS)

$(PROG):	$(OBJECTS) $(LIBINST)
	$(LINK.c) -o $@ $(OBJECTS) $(LDLIBS)
	$(POST_PROCESS)

$(LINK):	$$(LINKTO)
	$(RM) $@
	$(LN) $(LINKTO) $@

install:	all $(ROOTUSRSBINPROG) $(ROOTUSRSBINLINK)

clean:
	$(RM) $(OBJECTS)

lint:		lint_SRCS

include ../../Makefile.targ
