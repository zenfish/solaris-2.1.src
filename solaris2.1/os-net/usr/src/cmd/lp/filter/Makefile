#
# ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/filter/Makefile
#

include 		../Makefile.lp

ROOTLIBLPBIN =		$(ROOTLIBLP)/bin

SUBDIRS =		postscript

TXTS =			filter.mk

PROG =			slow.filter

ROOTLIBLPBINPROG =	$(PROG:%=$(ROOTLIBLPBIN)/%)

.KEEP_STATE :

all :			$(TXTS) $(PROG) $(SUBDIRS)

install :		$(PROG) $(ROOTLIBLPBINPROG) $(SUBDIRS)

$(ROOTLIBLPBIN)/% :	%
			$(INS.file)

clean clobber strip lint :	$(SUBDIRS)

$(SUBDIRS) :		FRC
			@cd $@; pwd; $(MAKE) $(TARGET)

FRC :

