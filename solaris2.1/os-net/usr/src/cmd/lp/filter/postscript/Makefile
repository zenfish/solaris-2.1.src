#
# ident	"@(#)Makefile	1.3	90/09/25 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/filter/postscript/Makefile
#

include 	../../Makefile.lp

SUBDIRS =	common		\
		postreverse	\
        	dpost		\
        	postprint	\
        	posttek		\
        	postdmd		\
        	postdaisy	\
        	postmd		\
		postplot	\
        	postscript	\
        	postio		\
		postcomm	\
		picpack		\
		download	\
        	font		\
		filtdesc	\
		macros

ROOTDIRS =	$(ROOTLIBLPPOST)

TXTS=		postscript.mk README

.KEEP_STATE:

all:  		$(TXTS) $(SUBDIRS)

install:	$(ROOTDIRS) $(SUBDIRS)

clean clobber strip lint :	$(SUBDIRS)

$(SUBDIRS):	FRC
		@cd $@; pwd; $(MAKE) $(TARGET)

$(ROOTDIRS):
		$(INS.dir)

FRC:
