#
# @(#)Makefile 1.5 92/09/03
#

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -O
MCSSTRING=@\(\#\)Solaris\ 2.1\ FCS\ November\ 1992

CFLAGS= ${OPTFLAG}

CDDIRS=bpgetfile

all:	${CDDIRS}
	echo "Make complete"

package::
	for i in ${CDDIRS}; do \
		(cd $$i; make strip 'MCSSTRING=${MCSSTRING}'); \
	done
	rm -rf ${PWD}/pkg/SUNWadmr
	pkgmk -o -d${PWD}/pkg -f${PWD}/pkg/prototype SUNWadmr
	/usr/sbin/pkgchk -d ${PWD}/pkg SUNWadmr

# mars audit
maudit:
	@if [ `uname -n` != "rmtc" ]; then \
		echo "Must run audits on rmtc" ; \
		exit 1 ; \
	fi
	/net/clovis/tools/bin/dev_audit pkg/SUNWadmr

$(CDDIRS)::
	@echo Making module: $@
	@cd $@; ${MAKE} 'OPTFLAG=${OPTFLAG}'

clean:
	@for i in ${CDDIRS}; do (echo clean $$i; cd $$i; ${MAKE} clean); done
	@rm -rf pkg/SUNWadmr
	@echo done cleaning
