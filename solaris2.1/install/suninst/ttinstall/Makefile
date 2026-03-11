# Makefile for ttinstall 
#
#ident      "@(#)Makefile 1.14 92/06/17 SMI"
#
SHELL	= /bin/sh

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -g
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

swLIB	= ibe/tinst_si.a disk/disk.a

SUBDIRS=disk ibe ui pf

CPPFLAGS=-c -Xt -DSVR4
LDFLAGS=${OPTFLAG}
CFLAGS=${OPTFLAG}

all:	${SUBDIRS}

${SUBDIRS}::
	@echo Making module: $@
	@cd $@; ${MAKE} OPTFLAG=${OPTFLAG} all

strip::
	@for i in ${SUBDIRS}; do \
		echo "strip $$i"; \
		(cd $$i; make strip 'MCSSTRING=${MCSSTRING}'); \
	done

messages::
	@for i in ${SUBDIRS}; do \
		(cd $$i; make messages ); \
	done

messages_test::
	@for i in ${SUBDIRS}; do \
		(cd $$i; make messages_test ); \
	done

clean::
	@for i in ${SUBDIRS}; do \
		echo "(cd $$i; ${MAKE} ${MFLAGS} clean);"; \
		(cd $$i; ${MAKE} ${MFLAGS} "LINTERR=${LINTERR}" clean); \
	done
	-rm -f core errs *.o *.BAK

