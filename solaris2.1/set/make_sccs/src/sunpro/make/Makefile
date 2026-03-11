#
# 
NSEPATH=../../..

include ${NSEPATH}/master.Makefile

SUBDIRS-4.0=4.1
SUBDIRS-5.0=4.1 svr4
SUBDIRS=${SUBDIRS-${TARG_RELEASE}}

# Needed so make in local dirs is not invoked, this causes core dump
MAKE-4.1 = /usr/bin/make
MAKE-5.0 = /usr/ccs/bin/make
MAKE = ${MAKE-${TARGET_RELEASE}}

all := TARGET=all
os_install := TARGET=os_install
install := TARGET=install
rinstall := TARGET=rinstall
clean := TARGET=clean
lint := TARGET=lint

all install os_install rinstall clean lint: $${SUBDIRS}

${SUBDIRS}: FRC
	cd $@; ${MAKE} ${TARGET}

FRC:
