#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

SUBDIRS=	misc port
TXTS=		PRESERVE README vi.mk

include ../Makefile.cmd

OWNER=	root
GROUP=	sys

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

ETCINITD= $(ROOTETC)/init.d
DIRS= $(ETCINITD)
ETCINITF= PRESERVE
ROOTETCINITF= $(ETCINITF:%=$(ETCINITD)/%)
$(ROOTETCINITF):=	FILEMODE =	744

$(ETCINITD)/% : %
	$(INS.file)

.KEEP_STATE:

all:	$(SUBDIRS) $(TXTS)
	@echo "Finished compiling..."

install: all $(SUBDIRS) $(DIRS) $(ROOTETCINITF)
	-$(RM) $(ROOTETC)/rc2.d/S02PRESERVE
	-$(LN) -f $(ROOTETC)/init.d/PRESERVE $(ROOTETC)/rc2.d/S02PRESERVE

$(DIRS):
	$(INS.dir)

clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
