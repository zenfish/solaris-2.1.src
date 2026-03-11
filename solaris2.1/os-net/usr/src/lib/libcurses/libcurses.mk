#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)libcurses.mk	1.7	92/07/14 SMI"	/* SVr4.0 1.20	*/

#
#	Curses Library High Level Makefile.
#
#	To INSTALL libcurses.a, the tic compiler and the tools type:
#
#		"make install"
#
#
#	To COMPILE libcurses.a, the tic compiler and the tools, type:
#
#		"make all"
#
#
#	To compile a particular file with normal compilation type:
#
#		"make FILES='<particular .o files>"
#
#
#	If debugging is desired then type:
#
#		"make O=debug FILES='<particular .o files>"
#
#
#	If tracing is desired then type:
#
#		"make O=trace FILES='<particular .o files>"
#
#
#	If profiling is desired then type:
#
#		"make O=profile FILES='<particular .o files>"
#
#
#	To compile only the tic compiler type:
#
#		"make tic"
#
#
#	To create cpio files for all directories type:
#		"make cpio"
#
#

#SHELL=/bin/sh
MAKE=make
ROOT=
LINK_MODE=
CCSBIN=$(ROOT)/usr/ccs/bin
CCSLIB=$(ROOT)/usr/ccs/lib
USRLIB = $(ROOT)/usr/lib
ENVPARMS=ROOT="$(ROOT)" CCSLIB="$(CCSLIB)" CCSBIN="$(CCSBIN)" LINK_MODE="$(LINK_MODE)" USRLIB="$(USRLIB)"

all:
	@cd ./screen ; $(MAKE) -f screen.mk rmhdrs $(ENVPARMS)
	@cd ./screen ; $(MAKE) -f screen.mk cktmp $(ENVPARMS)
	@cd ./screen ; $(MAKE) -f screen.mk $(ENVPARMS)

libcurses.a:
	#@cd ./screen ; $(MAKE) -f screen.mk rmhdrs $(ENVPARMS)
	#@cd ./screen ; $(MAKE) -f screen.mk cktmp $(ENVPARMS)
	@cd ./screen ; $(MAKE) -f screen.mk libcurses.a $(ENVPARMS)
	@echo
	@echo "Libcurses.a has been made."
	@echo

tools:
	@cd ./screen ; $(MAKE) -f screen.mk ools $(ENVPARMS)
	@cd ./screen ; $(MAKE) -f screen.mk lib-lcurses.ln $(ENVPARMS)
	@echo
	@echo "Libcurses/Terminfo tools have been made."
	@echo

tic:
	@cd ./screen ; $(MAKE) -f screen.mk tic $(ENVPARMS)
	@echo
	@echo "The tic compiler has been made."
	@echo

install:
	# make and install libcurses.a and tic
	@cd ./screen ; $(MAKE) -f screen.mk cktmp $(ENVPARMS)
	@cd ./screen ; $(MAKE) -f screen.mk install CC2=$(CC) ROOT2="" $(ENVPARMS)
	@echo
	@echo libcurses.a, the tic compiler, and associated tools have
	@echo been installed.
	@echo 
	@if [ "$(USRLIB)" != "/usr/lib" ];  then \
		echo; \
		echo Now make native tic for compiling core entries; \
		echo; \
		cd ./screen; /bin/make -f screen.mk CC=$(NATIVECC) LINK_MODE= ticclob tic; \
		echo; \
		echo The tic in $(ROOT)/usr/bin is built for the current environment.; \
		echo The tic found in  $(CROSS_TOOL_DIR) is built native for this processor.; \
		echo; \
		echo Install native tic in $(CROSS_TOOL_DIR); \
		echo; \
		install -f $(CROSS_TOOL_DIR) -m 777 tic; \
	fi

clean:
	@cd ./screen ; $(MAKE) -f screen.mk clean

clobber:
	@cd ./screen ; $(MAKE) -f screen.mk clobber

cpio:
	@echo
	@echo "\n\tBuilding cpio files in ${HOME}\n\n\t\c"
	@find . -print|cpio -ocud|split -10000 - ${HOME}/crs.`date +%m%d`.
	@echo "\n\tcpio files have been built\n"

bsd:
	@echo
	cd screen; mv -f screen.mk screen.mk.sysv; cp screen.mk.bsd screen.mk
	cd screen; make -f screen.mk rmident
	@echo "Curses has been converted for BSD"
	mv -f screen.mk.sysv screen.mk
# this has only been tested on 4.2BSD, but we assume libc has getopt.

