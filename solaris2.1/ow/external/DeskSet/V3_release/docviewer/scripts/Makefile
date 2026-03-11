#
# @(#)Makefile	1.3 8/21/91 Copyright 1989-1991 Sun Microsystems, Inc.
#

SUNOS_INSTALL	=	/usr/bin/install
SVR4_INSTALL	=	/usr/ucb/install
INSTALL		=	$($(TARG_SYS)_INSTALL)

all:	

ROOTPATH=../
include $(ROOTPATH)Makefile.master

EXECS		=	answerbook
SRCS		=	answerbook.sh.SVR4

#
# Tell make to keep track of dependencies automatically
#
.KEEP_STATE:

all all_dv1.1:	$(EXECS)

answerbook:	answerbook.sh.SVR4
	cp answerbook.sh.SVR4 answerbook

#
# This target will install the binary in $(PRODBINDIR)
#
install_dv1.1:	$(EXECS)
		$(INSTALL) -o bin -g bin -m 755 $(EXECS) $(PRODBINDIR)

#
# Don't use this target
#
install:

clean:
		rm -f $(EXECS) core

really_clean:
		sccs clean
		rm -f $(SRCS) $(EXECS) core *.BAK *~

list:
		@echo $(SRCS)
