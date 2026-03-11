#
#ident	"@(#)Makefile	1.3	90/09/01 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/face/src/vinstall/Makefile

SCRIPTS=	vsetup vmodify vdelete addmenu delmenu

TXTS=		vinstall.mk

# common command definitions
include		../../../Makefile.cmd

# common face definitions
include		../Makefile.com

ROOTDIRS=	$(ROOTVMBIN)

ROOTSCRIPTS=	$(SCRIPTS:%=$(ROOTVMBIN)/%)

FILEMODE=	755

.KEEP_STATE:

all: $(SCRIPTS) $(TXTS)

install: all $(ROOTDIRS) $(ROOTSCRIPTS)

$(ROOTDIRS):
	$(INS.dir)

clean lint:

clobber:
	$(RM) $(SCRIPTS)
