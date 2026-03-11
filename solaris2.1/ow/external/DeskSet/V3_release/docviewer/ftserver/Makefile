#
# @(#)Makefile	1.12 %G  Copyright 1990 Sun MicroSystems, Inc.
#

SUNOS_INSTALL	=	/usr/bin/install
SVR4_INSTALL	=	/usr/ucb/install
INSTALL		=	$($(TARG_SYS)_INSTALL)

all:

ROOTPATH=../
include $(ROOTPATH)Makefile.master

INSTALL_BIN	=	ftserver

SUNOS_SERVER	=	SUNOS_ftserver
SVR4_SERVER	=	SVR4_ftserver
SERVER		=	$($(TARG_SYS)_SERVER)

FILES		=	$(INSTALL_BIN)

all:		$(SERVER)


install:	$(FILES)
#
#	Install the executable and non-executable files
#
	$(INSTALL) -m 755 $(SERVER) $(PRODBINDIR)/$(INSTALL_BIN)

clean:

really_clean:
