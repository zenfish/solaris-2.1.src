#
# @(#)Makefile 1.33 92/09/03
#

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -O
MCSSTRING=@\(\#\)Solaris\ 2.1\ FCS\ November\ 1992

CFLAGS= ${OPTFLAG}


SUBDIRS=cdm		\
	cdmanager	\
	cdruninstall	\
	methods/clientid \
	acl \
	swm \
	swmtool \
	findcd \
	files \
	sysidtool \
	sys-unconfig

all:	${SUBDIRS}
	echo "Make complete"

package::
	for i in ${SUBDIRS}; do \
		(cd $$i; make strip 'MCSSTRING=${MCSSTRING}'); \
	done
	rm -rf ${PWD}/pkg/SUNWinst
	pkgmk -o -d${PWD}/pkg -f${PWD}/pkg/prototype SUNWinst
	/usr/sbin/pkgchk -d ${PWD}/pkg SUNWinst

audit:
	@if [ `uname -n` != "rmtc" ]; then \
		echo "Must run audits on rmtc" ; \
		exit 1 ; \
	fi
	/net/thor/release/tools/jupiter/bin/dev_audit pkg/SUNWinst

# mars audit
maudit:
	@if [ `uname -n` != "rmtc" ]; then \
		echo "Must run audits on rmtc" ; \
		exit 1 ; \
	fi
	/net/clovis/tools/bin/dev_audit pkg/SUNWinst

$(SUBDIRS): ENV
	@echo Making module: $@
	@cd $@; ${MAKE} 'OPTFLAG=${OPTFLAG}'

clean:
	@for i in ${SUBDIRS}; do (echo clean $$i; cd $$i; ${MAKE} clean); done
	@rm -rf pkg/SUNWinst
	@echo done cleaning

ENV:
	@if [ "${OPENWINHOME}" = "" ] ; then \
		echo "OPENWINHOME Undefined" ; \
		exit 1 ; \
	fi
