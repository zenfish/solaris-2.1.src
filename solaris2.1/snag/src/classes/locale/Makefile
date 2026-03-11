#
#ident	"@(#)Makefile	1.1	91/09/04 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Define the class name
CLASS	= 	locale

TXTS =
C =		C
HELP = 		help
L10N =		LC_MESSAGES

include ../Makefile.classes

ROOTADMINCLASSDIR =	$(ROOTADMINCLASS)/$(CLASS)
ROOTHELPLINK =		$(ROOTADMINCLASS)/$(HELP)
ROOT_LOCALE_C =		$(ROOTADMINCLASSDIR)/$(C)
ROOT_C_HELP =		$(ROOT_LOCALE_C)/$(HELP)
ROOT_C_L10N =		$(ROOT_LOCALE_C)/$(L10N)
RELHELP =		../$(CLASS)/$(C)/$(HELP)

.KEEP_STATE:

all install_h clean clobber lint: 

install:	all $(ROOTADMINCLASSDIR) $(ROOT_LOCALE_C) \
		$(ROOT_C_HELP)   $(ROOT_C_L10N) \
		$(ROOTHELPLINK)

$(ROOTADMINCLASSDIR):
	$(INS.dir)

$(ROOT_LOCALE_C):
	$(INS.dir)

$(ROOT_LOCALE_C)/%:
	$(INS.dir)

$(ROOTHELPLINK):
	-$(RM) $@; $(SYMLINK) $(RELHELP) $@
