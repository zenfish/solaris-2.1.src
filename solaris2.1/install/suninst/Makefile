#
# @(#)Makefile 1.31 92/09/03
#

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -O
MCSSTRING=@\(\#\)Solaris\ 2.1\ FCS\ November\ 1992

CFLAGS= ${OPTFLAG}

CDDIRS=files \
	ttinstall	\
	bootargs \
	413 \
	install_config \
	auto_install_sample

all:	${CDDIRS}
	@echo Making buildtoc
	@cd ttinstall/ui; ${MAKE} buildtoc 'OPTFLAG=${OPTFLAG}'
	echo "Make complete"

package::
	for i in ${CDDIRS}; do \
		(cd $$i; make strip 'MCSSTRING=${MCSSTRING}'); \
	done
	rm -rf ${PWD}/pkg/SUNWcdrom
	pkgmk -o -d${PWD}/pkg -f${PWD}/pkg/prototype SUNWcdrom
	/usr/sbin/pkgchk -d ${PWD}/pkg SUNWcdrom
	cp ttinstall/ui/buildtoc ../cdbuild/dot.files

audit:
	@if [ `uname -n` != "rmtc" ]; then \
		echo "Must run audits on rmtc" ; \
		exit 1 ; \
	fi
	/net/thor/release/tools/jupiter/bin/dev_audit pkg/SUNWinst

$(CDDIRS)::
	@echo Making module: $@
	@cd $@; ${MAKE} 'OPTFLAG=${OPTFLAG}'

messages:
	@rm -f install.po
	@(cd xgetsh; make)
	@for i in ${CDDIRS}; do \
		(cd $$i; make messages) ; \
	done
	@find . -name install.po -exec cat {} > tmp.po \;
	@mv tmp.po install.po

messages_test:
	@rm -f install.po
	@(cd xgetsh; make)
	@for i in ${CDDIRS}; do \
		(cd $$i; make messages_test) ; \
	done
	@find . -name install.po -exec cat {} > tmp.po \;
	@mv tmp.po install.po
	@msgfmt install.po


clean:
	@for i in ${CDDIRS}; do (echo clean $$i; cd $$i; ${MAKE} clean); done
	@rm -f *po *mo
	@rm -rf pkg/SUNWcdrom
	@echo done cleaning
