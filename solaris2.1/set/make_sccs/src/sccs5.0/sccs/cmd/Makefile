#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)cmd.mk	6.3"
#ident	"@(#)sccs:cmd/cmd.mk	6.16.1.12"
#
#

OWN	= bin
GRP	= bin
CC	= cc

CFLAGS--g = -g
CFLAGS-	  = -O
CFLAGS 	  = ${CFLAGS-${DBX}}

LDLIBS	=
LINT	= lint
LINTFLAGS =
CCSBIN	= $(ROOT)/usr/ccs/bin
CCSLIB	= $(ROOT)/usr/ccs/lib
HELPLIB = $(CCSLIB)/help
LINK_MODE =
LDFLAGS	=
CMDBASE	= ../..
INS	= $(CMDBASE)/install/install.sh
INSDIR	= $(CCSBIN)

STRIP--g =
STRIP-   = -s
STRIP	 = ${STRIP-${DBX}}

MAKE	= make
INC	= $(ROOT)/usr/include
INCSYS	= $(INC)/sys
INCLIST	= -I$(CMDBASE)/sgs/inc/common

ENVPARAMS = ROOT="$(ROOT)" OWN="$(OWN)" GRP="$(GRP)" CC="$(CC)" \
        CFLAGS="$(CFLAGS)" LDLIBS="$(LDLIBS)" LINT="$(LINT)" \
        LINTFLAGS="$(LINTFLAGS)" INS="$(INS)" INSDIR="$(INSDIR)" \
        STRIP="$(STRIP)" CCSBIN="$(CCSBIN)" CCSLIB="$(CCSLIB)" \
        HELPLIB="$(HELPLIB)" LINK_MODE="$(LINK_MODE)" \
        MAKE="$(MAKE)" AR="$(AR)" LORDER="$(LORDER)" \
        TSORT="$(TSORT)"

HDR	= ../hdr

LIBS = ../lib/comobj.a 	../lib/cassi.a 	../lib/mpwlib.a

C_CMDS = admin cdc comb delta get prs prt rmdel sact sccs unget	\
	val vc 	what

CMDS = $(C_CMDS) sccsdiff 

all:	 $(CMDS) help help2

%: %.o
	$(CC) $(LDFLAGS) $@.o $(LINK_MODE) $(LIBS) -o $@

%.o: %.c
	$(CC) -c $(INCLIST) $(INCSYS) $(CFLAGS) $<

cdc rmdel:	rmchg
	-rm -f $@
	-ln	rmchg $@

sact: unget
	-rm -f sact
	-ln unget sact

sccsdiff: sccsdiff.sh
	cp sccsdiff.sh sccsdiff
	chmod +x sccsdiff

# nse_install target is used when building the whole source heirarchy for
# the NSE,  install should be used when delivering for Jupiter or
# consequent releases of SunOS/svr4.
nse_install: all
	chmod 775 $(CMDS) help help2
	-chgrp $(GRP) $(CMDS) help2
	-chown $(OWN) $(CMDS) help2
	install -d ${INSDIR}
	install $(STRIP) $(CMDS) $(INSDIR)

install: all
	-chmod 775 $(CMDS) help help2
	install -d ${INSDIR}
	for i in ${CMDS}; do \
		/usr/sbin/install -f $(INSDIR) $$i; \
	done
	/usr/sbin/install -d  $(HELPLIB)/lib 
	/usr/sbin/install -f $(HELPLIB)/lib help2
	/usr/sbin/install -f $(INSDIR) help

get_only: get

install_codemgr: get $(INSDIR)/bin/get
	install -d $(INSDIR)/CodeManager/bin
	/usr/sbin/install -f $(INSDIR)/CodeManager/bin get

$(INSDIR)/bin/get: FRC
	@if [ ! -h $@ ]; then \
		echo install -d ${@D}; \
		install -d ${@D}; \
		echo rm -f $@; \
		rm -f $@; \
		echo ln -s ../CodeManager/bin/${@F} $@; \
		ln -s ../CodeManager/bin/${@F} $@; \
	fi


clean:
	-rm -f *.o
	-rm -f $(LINT_FILES)
	-rm -f rmchg


LINT_LIBS = ../lib/llib-lcom.ln \
	../lib/llib-lcassi.ln \
	../lib/llib-lmpw.ln

LINT_FILES = admin.out	comb.out delta.out get.out prs.out \
	unget.out val.out vc.out what.out

.c.out:
	rm -f $*.out
	$(LINT) $< $(LINTFLAGS) $(LINT_LIBS) > $*.out

lintit:	$(LINT_FILES)
	@echo "Library $(LLIBRARY) is up to date\n"

FRC:
