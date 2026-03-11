#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)libc.mk	1.7	92/07/14 SMI"	/* SVr4.0 1.27.3.3	*/
#
# makefile for libc
#
#
# The variable PROF is null by default, causing both the standard C library
# and a profiled library to be maintained.  If profiled object is not 
# desired, the reassignment PROF=@# should appear in the make command line.
#
# The variable IGN may be set to -i by the assignment IGN=-i in order to
# allow a make to complete even if there are compile errors in individual
# modules.
#
# See also the comments in the lower-level machine-dependent makefiles.
#

MAC=
VARIANT=
SGS=
CFLAGS=-O
PCFLAGS=
PFX=
CC=$(PFX)cc
AR=ar
LORDER=$(PFX)lorder
INS=install
ROOT=
CCSLIB=$(ROOT)/usr/ccs/lib
USRLIB=$(ROOT)/usr/lib
LIBP=$(CCSLIB)/libp
ABILIB=$(CCSLIB)/minabi
ABILIBP=$(CCSLIB)/minabi/libp
DONE=
PROF=
NONPROF=
PIC=
ABI=
DEFLIST=
OWN=bin
GRP=bin
ISANSI=TRUE
VERSDEF=
RTLD_DIR=../rtld

all:	all_objects
	if u3b15 || u3b5 || u3b2 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-DM32 ISANSI=$$ISANSI \
				archive_lib shared_lib abi_lib MACHINE=m32 ; \
	elif i386 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Di386 ISANSI=$$ISANSI \
				archive_lib shared_lib abi_lib MACHINE=i386 ; \
	elif sparc ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Dsparc ISANSI=$$ISANSI \
				archive_lib shared_lib abi_lib MACHINE=sparc ; \
	fi

archive:	archive_objects
	if u3b15 || u3b5 || u3b2 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-DM32 ISANSI=$$ISANSI \
				archive_lib MACHINE=m32 ; \
	elif i386 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Di386 ISANSI=$$ISANSI \
				archive_lib MACHINE=i386 ; \
	elif sparc ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Dsparc ISANSI=$$ISANSI \
				archive_lib MACHINE=sparc ; \
	fi

shared:		shared_objects
	if u3b15 || u3b5 || u3b2 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-DM32 ISANSI=$$ISANSI \
				shared_lib MACHINE=m32 ; \
	elif i386 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Di386 ISANSI=$$ISANSI \
				shared_lib MACHINE=i386 ; \
	elif sparc ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Dsparc ISANSI=$$ISANSI \
				shared_lib MACHINE=sparc ; \
	fi

abi:	abi_objects
	if u3b15 || u3b5 || u3b2 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-DM32 ISANSI=$$ISANSI \
				abi_lib MACHINE=m32 ; \
	elif i386 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Di386 ISANSI=$$ISANSI \
				abi_lib MACHINE=i386 ; \
	elif sparc ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Dsparc ISANSI=$$ISANSI \
				abi_lib MACHINE=sparc ; \
	fi

#all_objects:	rtld

all_objects:
	- $(CC) -E tstansi.c; if [ $$? = 0 ] ; \
	then ISANSI="TRUE"; TARGETS="prof pic abi nonprof" ; \
	else ISANSI="FALSE"; TARGETS="prof nonprof" ; \
	fi ; \
	if u3b15 || u3b5 || u3b2 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-DM32 ISANSI=$$ISANSI \
				TARGETS="$$TARGETS" specific MACHINE=m32 ; \
	elif i386 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Di386 ISANSI=$$ISANSI \
				TARGETS="$$TARGETS" specific MACHINE=i386 ; \
	elif sparc ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Dsparc ISANSI=$$ISANSI \
				TARGETS="$$TARGETS" specific MACHINE=sparc ; \
	fi

#shared_objects:	rtld

shared_objects:
	- $(CC) -E tstansi.c; if [ $$? = 0 ] ; \
	then ISANSI="TRUE"; TARGETS="prof pic nonprof" ; \
	else ISANSI="FALSE"; TARGETS="prof nonprof"; \
	fi ; \
	if u3b15 || u3b5 || u3b2 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-DM32 ISANSI=$$ISANSI \
				TARGETS="$$TARGETS" specific MACHINE=m32 ; \
	elif i386 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Di386 ISANSI=$$ISANSI \
				TARGETS="$$TARGETS" specific MACHINE=i386 ; \
	elif sparc ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Dsparc ISANSI=$$ISANSI \
				TARGETS="$$TARGETS" specific MACHINE=sparc ; \
	fi

#abi_objects:	rtld

abi_objects:
	- $(CC) -E tstansi.c; if [ $$? = 0 ] ; \
	then ISANSI="TRUE"; TARGETS="prof abi nonprof" ; \
	else ISANSI="FALSE";  TARGETS="prof nonprof" ; \
	fi ; \
	if u3b15 || u3b5 || u3b2 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-DM32 ISANSI=$$ISANSI \
				TARGETS="$$TARGETS" specific MACHINE=m32 ; \
	elif i386 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Di386 ISANSI=$$ISANSI \
				TARGETS="$$TARGETS" specific MACHINE=i386 ; \
	elif sparc ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Dsparc ISANSI=$$ISANSI \
				TARGETS="$$TARGETS" specific MACHINE=sparc ; \
	fi

archive_objects:
	#- TARGETS="prof nonprof"; 
	- TARGETS="nonprof"; \
	$(CC) -E tstansi.c; if [ $$? = 0 ] ; \
	then ISANSI="TRUE"; \
	else ISANSI="FALSE"; \
	fi ; \
	if u3b15 || u3b5 || u3b2 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-DM32 ISANSI=$$ISANSI \
				TARGETS="$$TARGETS" specific MACHINE=m32 ; \
	elif i386 ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Di386 ISANSI=$$ISANSI \
				TARGETS="$$TARGETS" specific MACHINE=i386 ; \
	elif sparc ;  \
	then $(MAKE) -e -f libc.mk DEFLIST=-Dsparc ISANSI=$$ISANSI \
				TARGETS="$$TARGETS" specific MACHINE=sparc ; \
	fi

specific:
	#
	# compile portable library modules
	cd port; $(MAKE) -f port.mk -e CC=$(CC) $(TARGETS)
	#
	# compile machine-dependent library modules
	if  [ "$(ISANSI)" = "TRUE" ] ; \
	then VERSDEF="-D__STDC__" ; \
	else VERSDEF="" ; \
	fi ; \
	cd $(MACHINE); $(MAKE) -f $(MACHINE).mk -e CC=$(CC) ISANSI=$(ISANSI) VERSDEF=$$VERSDEF $(TARGETS)

rtld:
	# make the rtld objects
	cd $(RTLD_DIR); $(MAKE) -f rtld.mk $(ENVPARMS)

archive_lib:
	#
	# place portable modules in "object" directory, then overlay
	# 	the machine-dependent modules.
	-rm -rf object
	mkdir object
	find port $(MACHINE) -name '*.o' -print | \
	xargs sh -sc 'cp "$$@" object'
	#$(PROF)find port $(MACHINE) -name '*.p' -print | xargs sh -sc 'cp "$$@" object'
	#
	# delete temporary libraries
	-rm -f lib.libc
	#$(PROF)-rm -f libp.libc
	#
	# set aside run-time modules, which don't go in library archive!
	cd object; for i in *crt?.o values-Xt.o values-Xa.o values-Xc.o; do mv $$i ..; done
	#
	# build archive out of the remaining modules.
	cd object; $(MAKE) -e -f ../$(MACHINE)/$(MACHINE).mk archive \
		AR=$(AR)  LORDER=$(LORDER) PROF=@# MAC=$(MAC) \
		ISANSI=$ISANSI
	-rm -rf object
	#
	$(DONE)

shared_lib:
	#
	# place portable modules in "object" directory, then overlay
	# 	the machine-dependent modules.
	-rm -rf object
	mkdir object
	cp port/*/[_a-m]*.o object
	cp port/*/[n-z]*.o object
	cp port/*/[_a-m]*.P object
	cp port/*/[n-z]*.P object
	cp $(MACHINE)/*/[_a-m]*.o object
	cp $(MACHINE)/*/[n-z]*.o object
	cp $(MACHINE)/*/[_a-m]*.P object
	cp $(MACHINE)/*/[n-z]*.P object
	cp $(RTLD_DIR)/$(MACHINE)/*.o object
	#
	# delete temporary libraries
	-rm -f libc.so
	#
	# set aside run-time modules, which don't go in library archive!
	cd object; for i in *crt?.o values-Xa.o values-Xc.o; do mv $$i ..; done; \
	cp values-Xt.o ..
	#
	# build archive out of the remaining modules.
	cd object; $(MAKE) -e -f ../$(MACHINE)/$(MACHINE).mk shared \
		AR=$(AR)  LORDER=$(LORDER) PROF=$(PROF) MAC=$(MAC) \
		ISANSI=$ISANSI
	-rm -rf object
	#
	$(DONE)

abi_lib:
	#
	# place portable modules in "object" directory, then overlay
	# 	the machine-dependent modules.
	-rm -rf object
	mkdir object
	cp port/*/[_a-m]*.o object
	cp port/*/[n-z]*.o object
	cp port/*/[_a-m]*.A object
	cp port/*/[n-z]*.A object
	cp $(MACHINE)/*/[_a-m]*.o object
	cp $(MACHINE)/*/[n-z]*.o object
	cp $(MACHINE)/*/[_a-m]*.A object
	cp $(MACHINE)/*/[n-z]*.A object
	cp $(RTLD_DIR)/$(MACHINE)/*.o object
	#
	# delete temporary libraries
	-rm -f libabi.so
	#
	# set aside run-time modules, which don't go in library archive!
	cd object; for i in *crt?.o values-Xt.o values-Xa.o values-Xc.o; do mv $$i ..; done
	#
	# build archive out of the remaining modules.
	cd object; $(MAKE) -e -f ../$(MACHINE)/$(MACHINE).mk abi_lib \
		AR=$(AR)  LORDER=$(LORDER) PROF=$(PROF) MAC=$(MAC) \
		ISANSI=$(ISANSI)
	-rm -rf object
	#
	$(DONE)

move:	move_archive
	#
	# move the shared and abi libraries into the correct directories
	$(INS) -m 644 -u $(OWN) -g $(GRP) -f $(CCSLIB) libc.so ; \
	rm -f libc.so
	$(INS) -m 755 -u $(OWN) -g $(GRP) -f $(USRLIB) libc.so.1 ; \
	rm -f libc.so.1
	ln $(CCSLIB)/libc.so $(LIBP)/libc.so
	if [ ! -d $(ABILIB) ]; then \
		mkdir $(ABILIB); \
	fi
	mv libabi.so libc.so ; \
	$(INS) -m 644 -u $(OWN) -g $(GRP) -f $(ABILIB) libc.so ; \
	rm -f libc.so
	$(INS) -m 755 -u $(OWN) -g $(GRP) -f $(USRLIB) ld.so.1 ; \
	rm -f ld.so.1
	if [ ! -d $(ABILIBP) ]; then \
		mkdir $(ABILIBP); \
	fi
	ln $(ABILIB)/libc.so $(ABILIBP)/libc.so

move_archive:
	#
	# move the library or libraries into the correct directory
	for i in *crt?.o values-Xt.o values-Xa.o values-Xc.o;  \
	do $(INS) -m 644 -u $(OWN) -g $(GRP) -f $(CCSLIB) $$i; \
	rm -f $$i ; done
	mv lib.libc libc.a ; \
	$(INS) -m 644 -u $(OWN) -g $(GRP) -f $(CCSLIB) libc.a ; \
	rm -f libc.a
	#$(PROF) if [ ! -d $(LIBP) ]; then \
	#$(PROF) mkdir $(LIBP); \
	#$(PROF) fi
	#$(PROF)mv libp.libc libc.a ; \
	#$(PROF)$(INS) -m 644 -u $(OWN) -g $(GRP) -f $(LIBP) libc.a ; \
	#rm -f libc.a

#install:	all move
# XXX temporary until shared libraries can be built.
install: install_archive

install_archive:	archive move_archive

clean:
	#
	# remove intermediate files except object modules and temp library
	-rm -rf obj*
	cd port ;  $(MAKE) -f port.mk clean
	if u3b15 || u3b5 || u3b2 ;   then cd m32 ;   $(MAKE) clean ; fi
	if i386 ;  then cd i386 ;  $(MAKE) clean ; fi
	if sparc ;  then cd sparc ;  $(MAKE) -f sparc.mk clean ; fi

clobber:
	#
	# remove intermediate files
	-rm -rf *.o lib*.libc obj*
	-rm -rf *.o libc.so libabi.so libc.so.1 ld.so.1
	cd port ;  $(MAKE) -f port.mk clobber
	if u3b15 || u3b5 || u3b2 ;   then cd m32 ;   $(MAKE) clobber ; fi
	if i386 ;  then cd i386 ;  $(MAKE) clobber ; fi
	if sparc ;  then cd sparc ;  $(MAKE) -f sparc.mk clobber ; fi
