#
#ident	"@(#)Makefile	1.3	90/09/01 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/face/src/filecab/fileb/Makefile

PROG=		chkperm creaserve delserve face listserv \
		mnucheck modserv termtest
SCRIPTS=	basename chexec chkterm color_chk dir_copy \
		dir_creat dir_move frame_chk ichexec \
		identify setenv
DATAFILE=	.facerc

include		../../../../Makefile.cmd

SRCS=		$(PROG:%=%.c)

TXTS=		fileb.mk

CPPFLAGS = 	-I../inc $(CPPFLAGS.master)
CLOBBERFILES=	$(SCRIPTS)

# include common face definitions and install rules
include ../../Makefile.com

ROOTDIRS=	$(ROOTVMSYS) $(ROOTOASYS) \
		$(ROOTVMBIN) $(ROOTVMLIB) $(ROOTOABIN)

VMLIBF=		services
OAPROG=		termtest identify setenv
VMPROG=		face dir_move dir_copy dir_creat chkperm creaserve \
		listserv delserve ichexec chexec chkterm basename \
		mnucheck modserv color_chk frame_chk

ROOTDATAFILE=	$(DATAFILE:%=$(ROOTVMLIB)/%)
ROOTVMLIBF=	$(VMLIBF:%=$(ROOTVMLIB)/%)
ROOTVMPROG=	$(VMPROG:%=$(ROOTVMBIN)/%)
ROOTOAPROG=	$(OAPROG:%=$(ROOTOABIN)/%)

FILEMODE=	755

# conditional assignments
#
termtest := LDLIBS += -lgen

$(ROOTVMLIBF):=		FILEMODE=	644
$(ROOTDATAFILE):=	FILEMODE=	600
$(ROOTVMBIN)/chkperm:=	FILEMODE=	6755

.KEEP_STATE:

all: $(PROG) $(SCRIPTS) $(DATAFILE) $(VMLIBF) $(TXTS)

$(DATAFILE):
	$(RM) $@; touch $@

install: all $(ROOTDIRS) $(ROOTVMLIBF) $(ROOTVMPROG) $(ROOTOAPROG) \
	$(ROOTDATAFILE)

$(ROOTDIRS):
	$(INS.dir)

clean:

lint:	lint_SRCS

include ../../../../Makefile.targ
