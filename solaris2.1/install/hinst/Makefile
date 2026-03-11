#
# @(#)Makefile 1.7 92/08/10
# Makefile for the hinst package
# hinst package will then reside in pkg/pkg/SUNWhinst
#

MCSSTRING=@\(\#\)Solaris\ 2.1\ FCS\ November\ 1992

all:
	cd mktp; make 'MCSSTRING=${MCSSTRING}'
	cd src; make 'MCSSTRING=${MCSSTRING}'
	cd pkg; make

audit:
	@if [ `uname -n` != "rmtc" ]; then \
		echo "Must run audits on rmtc" ; \
		exit 1 ; \
	fi
	/net/thor/release/tools/jupiter/bin/dev_audit pkg/SUNWhinst

# mars audit
maudit:
	@if [ `uname -n` != "rmtc" ]; then \
		echo "Must run audits on rmtc" ; \
		exit 1 ; \
	fi
	/net/clovis/tools/bin/dev_audit pkg/SUNWhinst

clean:
	cd mktp; make clean
	cd src; make clean
	cd pkg; make clean
