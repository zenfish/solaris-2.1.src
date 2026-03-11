#
# @(#)Makefile	1.2 10/10/91 Copyright 1991 SunSoft, Inc.
#

all:

ROOTPATH=../
include $(ROOTPATH)Makefile.master

CHMOD		=	chmod
CP		=	cp

SUNOS_INSTALL	=	/usr/bin/install
SVR4_INSTALL	=	/usr/ucb/install
INSTALL		=	$($(TARG_SYS)_INSTALL)

SRCS		=	abmerge.ksh \
			abmform.ksh \
			xtocmerge.ksh

BINS		=	abmerge \
			abmform \
			xtocmerge

all:		$(BINS)

.SUFFIXES:
.SUFFIXES:	.ksh .ksh~ $(SUFFIXES)

.ksh:
	$(CP) $< $@; $(CHMOD) 755 $@

install:	all
	$(INSTALL) -o bin -g bin -m 755 $(BINS) $(PRODBINDIR)

clean:
		$(RM) $(BINS) core

really_clean:
		$(RM) $(BINS) core *~
		sccs clean

list:
		@echo Makefile $(SRCS)
