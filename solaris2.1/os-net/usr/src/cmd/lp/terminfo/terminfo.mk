#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)terminfo.mk	1.2	89/11/27 SMI"	/* SVr4.0 1.7	*/
#
# Makefile for the Terminfo entries for AT&T printers 
#
#   Note: The generic entries that compile into /G
#	  are not tested with that particular printer.
#	  Only AT&T emulations are tested.
#
# 7-11-89


USRLIB	=	$(ROOT)/usr/lib
TERMINFO=	$(USRLIB)/terminfo

#
# IFDIR is relative to $(TERMINFO)
#
IFDIR	=	if

WORKDIR	=	./working

DMODES	=	u=rwx,go=rx
FMODES	=	ugo=r


SRCS	= \
		citoh.ti \
		daisy.ti \
		dec.ti \
		epson.ti \
		hplaser.ti \
		ibm.ti \
		593.ti \
		57x.ti \
		58x.ti \
		45x.ti \
		47x.ti \
		477.ti \
		495.ti \
		40.ti \
		44x.ti \
		53x0.ti



#
# The tic program will get use= references from previously
# compiled entries found in $TERMINFO, if any. But this may
# screw things up because we want the use= references to
# come from the new source files. Thus we compile the entries
# into a temporary directory that is initially empty.
#
all:		$(WORKDIR)

$(WORKDIR):	$(SRCS) 
	if [ -d $(WORKDIR) ]; \
	then \
		rm -fr $(WORKDIR); \
	fi
	mkdir $(WORKDIR)
	for ti in $(SRCS); \
	do \
		TERMINFO=$(WORKDIR) tic -v $$ti; \
	done
	if [ ! -d $(IFDIR) ]; \
	then \
		mkdir $(WORKDIR)/$(IFDIR); \
		chmod $(DMODES) $(WORKDIR)/$(IFDIR); \
	fi

install:	all
	if expr "$(TERMINFO)" : '^\.*' >/dev/null; \
	then \
		dir=`pwd`/$(TERMINFO); \
		cd $(WORKDIR); \
		find . -print | cpio -dump $$dir >/dev/null; \
	else \
		cd $(WORKDIR); \
		find . -print | cpio -dump $(TERMINFO) >/dev/null; \
	fi

clean:
	rm -fr $(WORKDIR)

clobber:	clean

strip:

tiu:
	echo '#ident\t"@(#)nlp:terminfo/Makefile	1.7"' > printers.ti
	for i in $(SRCS); \
	do \
	    echo "Processing $$i ...\c"; \
	    pget -s -p lp:terminfo/$$i >> printers.ti; \
	    echo "...done"; \
	done

listsource:
	@ls Makefile $(SRCS) 
