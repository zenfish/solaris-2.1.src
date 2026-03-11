#
#ident	"@(#)Makefile	1.3	90/09/01 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# /usr/src/cmd/face/src/xx/Makefile

include		../../../Makefile.cmd

# include common face definitions and rules
include		../Makefile.com

PROG=		slash facesuspend
SHFILES=	chksys unix
SRCs=		slash.c suspend.c

TXTS=		xx.mk
TEXTS=		initial.txt cmdfile.txt

SUBDIRS=	../../HELP ../../OBJECTS

ROOTDIRS=	$(ROOTVMSYS) $(ROOTVMBIN) $(ROOTVMLIB)

ROOTFILES=	$(PROG) $(SHFILES)

ROOTCMDS=	$(ROOTFILES:%=$(ROOTVMBIN)/%)
ROOTTEXTS=	$(TEXTS:%.txt=$(ROOTVMBIN)/%)

# local libraries
LOCALLIB = ../proc/libproc.a
facesuspend := LDLIBS += $(LOCALLIB)

CPPFLAGS = 	-I../filecab/inc $(CPPFLAGS.master)

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint


$(ROOTCMDS):=		FILEMODE=	755
$(ROOTTEXTCMDS):=	FILEMODE=	644

.KEEP_STATE:

all: $(PROG) $(SHFILES) $(TXTS) $(TEXTS) $(SUBDIRS)

facesuspend: suspend.c $(LOCALLIB)
	$(LINK.c) -o $@ suspend.c $(LDLIBS)

# check if local libraries are up to date
$(LOCALLIB): FRC
	@cd $(@D); pwd; $(MAKE) $(MFLAGS) all
	@pwd

install: all $(ROOTDIRS) $(ROOTCMDS) $(ROOTTEXTS) $(SUBDIRS)

$(ROOTDIRS):
	-$(INS.dir)

$(ROOTVMBIN)/% : %.txt
	$(INS.rename)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

clean:

lint: lint_SRCS

FRC:

include ../../../Makefile.targ
