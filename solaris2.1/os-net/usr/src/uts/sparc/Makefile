#
# uts/sparc/Makefile
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#ident	"@(#)Makefile	1.5	92/11/02 SMI"
#
#	This makefile drives the production of all implementation architecture
#	independent modules for the SPARC processor. (For those unsure, this
#	means the module will run on all SPARC processor based machines
#	running SunOS.)
#
#	No such modules currently exist.

UTSBASE = ..

include $(UTSBASE)/sparc/Makefile.sparc

#
#
#
all		:=	TARGET= all
install		:=	TARGET= install
clean		:=	TARGET= clean
clobber		:=	TARGET= clobber
lint		:=	TARGET= lint
lintlib		:=	TARGET= lintlib
clean.lint	:=	TARGET= clean.lint

.KEEP_STATE:

all install clean clobber lint lintlib clean.lint: $(KMODS) devfs

$(KMODS) devfs:	FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

install_h:	FRC
	@cd sys; pwd; $(MAKE) install_h

FRC:

