#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)lpsched.mk	1.3	90/03/05 SMI"	/* SVr4.0 1.23	*/
#
# Makefile for LP scheduler trio
#

TOP	=	../..

include ../../common.mk

DEBUG	=	-O
LINT	=	$(PFX)lint
##########
#
# If you add directories other than one level deep
# you'll have to change the code below.
##########
CMDDIRS= \
		lpNet \
		lpsched

all:		cmds

install:
	for dir in $(CMDDIRS); \
	do \
		cd ./$$dir; \
		$(MAKE) -f $${dir}.mk DEBUG="$(DEBUG)" STRIP=$(STRIP) install LINT="$(LINT)"; \
		cd ..; \
	done

clean:
	for dir in $(CMDDIRS); \
	do \
		cd ./$$dir; \
		$(MAKE) -f $${dir}.mk clean LINT="$(LINT)"; \
		cd ..; \
	done

clobber:
	for dir in $(CMDDIRS); \
	do \
		cd ./$$dir; \
		$(MAKE) -f $${dir}.mk clobber LINT="$(LINT)"; \
		cd ..; \
	done

strip:
	for dir in $(CMDDIRS); \
	do \
		cd ./$$dir; \
		$(MAKE) -f $${dir}.mk DEBUG="$(DEBUG)" STRIP=$(STRIP) strip LINT="$(LINT)"; \
		cd ..; \
	done

realinstall:	
	for dir in $(CMDDIRS); \
	do \
		cd ./$$dir; \
		$(MAKE) -f $${dir}.mk DEBUG="$(DEBUG)" LINT="$(LINT) realinstall SYMLINK="$(SYMLINK)"; \
		cd ..; \
	done

cmds:
	for dir in $(CMDDIRS); \
	do \
		cd ./$$dir; \
		$(MAKE) -f $${dir}.mk DEBUG="$(DEBUG)" LINT="$(LINT)"; \
		cd ..; \
	done

lint:
	for dir in $(CMDDIRS); \
	do \
		cd ./$$dir; \
		$(MAKE) -f $${dir}.mk DEBUG="$(DEBUG)" lint LINT="$(LINT)"; \
		cd ..; \
	done
