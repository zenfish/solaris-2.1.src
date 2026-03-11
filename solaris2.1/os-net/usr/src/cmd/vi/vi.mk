#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)vi.mk	1.7	92/07/14 SMI"	/* SVr4.0 1.33	*/

#	Makefile for vi

ROOT =

DIR = $(ROOT)/usr/bin

DIRS = $(ROOT)/etc/init.d $(ROOT)/etc/rc2.d

INC = $(ROOT)/usr/include

LDFLAGS =

CFLAGS = -O -I$(INC)

INS = install

STRIP = strip

SIZE = size

MAKEFILE = vi.mk

VIMAKE = $(MAKE) -f $(MKFILE) ROOT=$(ROOT)  DIR=$(DIR)

MKDIR = port
MKFILE = port.mk.usg         

ALL : all

all : 
	@echo "\n\t>Making commands."
	cd misc; $(MAKE)  -f misc.mk ROOT=$(ROOT) all; cd ..
	cd $(MKDIR) ; $(VIMAKE) all ; cd ..
	@echo "Finished compiling..."

install: all $(DIRS)
	cd misc; $(MAKE) -f misc.mk ROOT=$(ROOT) DIR=$(DIR) install 
	@echo "\n\t> Installing ex object."
	cd $(MKDIR) ; $(VIMAKE) install
	@echo "\n\t> Creating PRESERVE scripts."
	$(INS) -f $(ROOT)/etc/init.d -m 444 -u root -g sys PRESERVE
	-rm -f $(ROOT)/etc/rc2.d/S02PRESERVE
	-ln -f $(ROOT)/etc/init.d/PRESERVE $(ROOT)/etc/rc2.d/S02PRESERVE

$(DIRS):
	if [ ! -d $(ROOT)/etc/init.d ];  \
	then \
		mkdir $(ROOT)/etc/init.d ;\
		 $(CH)chmod 755 $(ROOT)/etc/init.d; \
		 $(CH)chgrp sys $(ROOT)/etc/init.d; \
		 $(CH)chown root $(ROOT)/etc/init.d; \
	fi; \
	if [ ! -d $(ROOT)/etc/rc2.d ]; \
	then  \
		mkdir $(ROOT)/etc/rc2.d; \
		 $(CH)chmod 755 $(ROOT)/etc/rc2.d; \
		 $(CH)chgrp sys $(ROOT)/etc/rc2.d; \
		 $(CH)chown root $(ROOT)/etc/rc2.d; \
	fi
	

size: all
	cd misc ; $(MAKE) -f misc.mk ROOT=$(ROOT) DIR=$(DIR)  size ; cd ..
	cd $(MKDIR) ; $(VIMAKE) size ; cd ..

strip: all
	cd misc ; $(MAKE) -f misc.mk ROOT=$(ROOT) DIR=$(DIR)  strip ; cd ..
	cd $(MKDIR) ; $(VIMAKE) strip ; cd ..

#
# Cleanup procedures
#
clobber: 
	cd misc ; $(MAKE)  -f misc.mk ROOT=$(ROOT) clobber ; cd ..
	cd port; \
	$(VIMAKE) clobber ;

clean:
	cd misc ; $(MAKE)  -f misc.mk ROOT=$(ROOT) clean ; cd ..
	cd port; \
	$(VIMAKE) clean ;

#	These targets are useful but optional

partslist:
	cd misc ; $(MAKE) -f misc.mk ROOT=$(ROOT) partslist ; cd ..
	cd $(MKDIR) ; $(VIMAKE) partslist ; cd ..

productdir:
	cd misc ; $(MAKE)  -f misc.mk ROOT=$(ROOT) productdir ; cd ..
	cd $(MKDIR) ; $(VIMAKE) productdir ; cd ..

product:
	cd misc ; $(MAKE)  -f misc.mk ROOT=$(ROOT) product ; cd ..
	cd $(MKDIR) ; $(VIMAKE) product ; cd ..

srcaudit:
	cd misc ; $(MAKE)  -f misc.mk ROOT=$(ROOT) srcaudit ; cd ..
	cd $(MKDIR) ; $(VIMAKE) srcaudit ; cd ..
