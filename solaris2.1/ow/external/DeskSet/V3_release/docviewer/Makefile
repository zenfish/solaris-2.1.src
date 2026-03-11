#
# @(#)Makefile	1.32 29 Jan 1992 Copyright 1989-1991 Sun Microsystems, Inc.
#

all:	

ROOTPATH=
include $(ROOTPATH)Makefile.master

DBX		=	-Qoption cfront +a0
OPTIM		=	$(DBX) -O2
#DEBUG		=	-DDEBUG
DEBUG		=
LOG		=

SUNOS_DEFINES	=	$(DEBUG) $(LOG)
SVR4_DEFINES	=	$(DEBUG) -DSVR4 -DSYSV
JLE_DEFINES	=	$(DEBUG) $(LOG)
DEFINES		=	$($(TARG_SYS)_DEFINES)

SUNOS_INSTALL	=	/usr/bin/install
SVR4_INSTALL	=	/usr/ucb/install
INSTALL		=	$($(TARG_SYS)_INSTALL)


#
# The following directories are needed to build all of DocViewer.
#
DIRS		=	include \
			usr.lib \
			lib \
			tools \
			viewer \
			navigator

MANSECTIONS	=	1 5 8

MANS1		=	bookinfo.1 docviewer.1 helpopen.1 \
			helpviewer.1 navigator.1 \
			viewopen.1 viewprint.1
MANS5		=	bookinfo.5
MANS8		=	mkbookinfo.8

MAKE		+=	"OPTIM=$(OPTIM)" "DEFINES=$(DEFINES)"


all clean really_clean install_sources:
	for dir in $(DIRS); \
	do \
		(cd $$dir; \
			echo ----- start `pwd` -----; \
			$(MAKE) $(MFLAGS) $@ ; \
			echo ----- end   `pwd` -----; \
			) ;\
	done

install: install_man
	$(INSTALL) -d -o bin -g bin -m 755 $(PRODBINDIR)
	$(INSTALL) -d -o bin -g bin -m 755 $(PRODLIBDIR)
	for dir in $(DIRS); \
	do \
		(cd $$dir; \
			echo ----- start `pwd` -----; \
			$(MAKE) $(MFLAGS) $@ ; \
			echo ----- end   `pwd` -----; \
			) ;\
	done

install_man: $(MANS1:%=man/man1/%) $(MANS5:%=man/man5/%) $(MANS8:%=man/man8/%)
	$(INSTALL) -d -o bin -g bin -m 755 $(MANDIR)
	$(INSTALL) -d -o bin -g bin -m 755 $(MANDIR)/man1
	$(INSTALL) -d -o bin -g bin -m 755 $(MANDIR)/man5
	$(INSTALL) -d -o bin -g bin -m 755 $(MANDIR)/man8
	for file in $(MANS1); \
   		do ($(INSTALL) -m 644 man/man1/$${file} \
					$(MANDIR)/man1;) \
	done
	for file in $(MANS5); \
   		do ($(INSTALL) -m 644 man/man5/$${file} \
					$(MANDIR)/man5;) \
	done
	for file in $(MANS8); \
   		do ($(INSTALL) -m 644 man/man8/$${file} \
					$(MANDIR)/man8;) \
	done

