#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)libucb.mk	1.2	92/07/14 SMI"
#
# makefile for libc
#
#
CFLAGS=-O
PFX=
CC=$(PFX)cc
AR=$(PFX)ar
LORDER=$(PFX)lorder
TSORT=$(PFX)tsort
LIB=$(ROOT)/usr/ucblib
DONE=
PROF=
NONPROF=
DEFLIST=
OWN=bin
GRP=bin

all: specific

specific:
	#
	# compile portable library modules
	cd port; make -e CC=$(CC) $(INS)
	cd sparc; make -e
	#
	# place portable modules in "object" directory, then overlay
	# 	the machine-dependent modules.
	-rm -rf object
	mkdir object
	cp port/*/*.o object
	cp sparc/*/*.o object
	#
	# delete temporary libraries
	-rm -f lib.libucb
	#
	# build archive out of the remaining modules.
	cd object; make -e -f ../sparc/makefile archive \
		AR=$(AR)  LORDER=$(LORDER) PROF=$(PROF) MAC=$(MAC)
	-rm -rf object
	#
	$(DONE)

install: all
	#
	# move the library or libraries into the correct directory
	mv lib.libucb lib$(VARIANT)ucb.a ; \
	install -m 644 -u $(OWN) -g $(GRP) -f $(LIB) lib$(VARIANT)ucb.a ; \
	rm -f lib$(VARIANT)ucb.a

clean:
	#
	# remove intermediate files except object modules and temp library
	-rm -rf lib*.contents obj*
	cd port ;  make clean
	cd sparc; make clean

clobber:
	#
	# remove intermediate files
	-rm -rf *.o lib*.libucb lib*.contents obj*
	cd port; make clobber
	cd sparc; make clobber
