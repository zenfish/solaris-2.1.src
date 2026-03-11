#
# @(#)Makefile 1.41 89/10/05 SMI;
#

.INIT:
	-@( sccs get -s Makefile Makefile.master > /dev/null 2>&1 )

DESTDIR=
DIRS= man1 man1b man1c man1f man1m man1s man2 man3 man3b man3c man3e man3g \
	man3i man3k man3m man3n man3r man3s man3x man4 man4b man5 man6 \
	man7 man9 man9e man9f man9s manl mann
ALL= man1 man1b man1c man1f man1m man1s man2 man3 man3b man3c man3e man3g \
	man3i man3k man3m man3n man3r man3s man3x man4 man4b man5 man6 \
	man7 man9 man9e man9f man9s
MANBINDIR=     /usr/src/man/source/proto/usr
PKGINFODIR=    /usr/src/man/source/pkg
PKGNAME=       SUNWman
PROTOTMPLT=    ${PKGINFODIR}/manpage.proto.tmplt
PROTOTYPE=     ${PKGINFODIR}/prototype
SPOOLDEV=      ${PKGINFODIR}/packages
MEDIADEV=      /dev/rst8k
CPIODEV=       /dev/rst8
LOGFILE=       M.$@.`date +\%d\%m\%y.\%H\%M\%S`

all: Makefile.master FRC
	@set -x; for i in $(ALL); do ( cd $$i; $(MAKE) ${MFLAGS}); done

extract: Makefile.master FRC
	@set -x; for i in $(ALL); do ( cd $$i; $(MAKE) ${MFLAGS} $@); done

install: all
	install -d -m 755 ${DESTDIR}/usr/share
	install -d -m 755 ${DESTDIR}/usr/share/man
	rm -rf ${DESTDIR}/usr/man
	ln -s share/man ${DESTDIR}/usr/man
	install -s -m 755 -f ${DESTDIR}/usr/share/man man.cf
	@set -x;for i in ${DIRS}; do \
		install -d -m 755 ${DESTDIR}/usr/share/man/$$i; \
		done
	@set -x;for i in $(ALL); do \
		( cd $$i; $(MAKE) ${MFLAGS} install DESTDIR=$(DESTDIR)); \
		done

px showprint check: Makefile.master
	@set -x;for i in $(ALL); do ( cd $$i; $(MAKE) ${MFLAGS} $@ ); done

clean: Makefile.master
	-@set -x;for i in $(ALL); do ( cd $$i; $(MAKE) ${MFLAGS} $@ ); done
#	-rm -f badpaths badpgrefs titles no.ix badnames badhf spell badtroff

FRC:

prep: FRC
	-$(MAKE) -f Prepfile

update clone pinstall:
	-$(MAKE) -f Printfile $@

#
#  Package targets
#

#
# Create the prototype file for the package
#
pkgproto:
	-@echo "$@: START Creating ${PKGNAME} prototype file == `date`"
	@(cd ${MANBINDIR}; \
	 echo "=== Working in `pwd` ==="; \
	 which pkgproto; \
	 cp ${PROTOTMPLT} ${PROTOTYPE}; chmod +w ${PROTOTYPE}; \
	 find . -print \
		| pkgproto | sed -e 's/^d none share 0755 bin bin/d none share 0755 root sys/' \
		-e 's/^f none share\/man\/man.cf 0755 bin bin/v none share\/man\/man.cf 0755 bin bin/' \
	 >> ${PROTOTYPE}; \
	 date; \
	)
	# 1> ${LOGFILE} 2>&1


#
# Create the package by putting it into a temporary spool directory
#
spoolpkg:	pkgproto
	-@echo "$@: START Spooling ${PKGNAME} package == `date`"
	@(cd ${PKGINFODIR}; \
	 install -d ${SPOOLDEV}; \
	 echo "=== Working in `pwd` ==="; \
	 which pkgmk; \
	 time pkgmk -r ${MANBINDIR} -d ${SPOOLDEV} -f ${PROTOTYPE}; \
	 date; \
	)


#
# Create the cpio archive of the package for release engineering's use
#
cpiopkg:	spoolpkg
	-@echo "$@: START Creating ${PKGNAME} cpio archive == `date`"
	@(echo "$@: Erasing media"; mt -f ${CPIODEV} erase; \
	 cd ${SPOOLDEV}; \
	 echo "=== Working in `pwd` ==="; \
	 find . -depth -print | cpio -ocBv > ${CPIODEV}; \
	 date; \
	)
	# 1> ${LOGFILE} 2>&1
	-@echo "$@: DONE Creating ${PKGNAME} cpio archive == `date`"


#
# Create a ABI package for independent delivery to customers
#
mediapkg :	${MANBINDIR}	# install
	-@echo "$@: START Installable ${PKGNAME} package == `date`"
	@(echo "$@: Erasing media"; mt -f ${MEDIADEV} erase; \
	 cd ${PKGINFODIR}; \
	 echo "=== Working in `pwd` ==="; \
	 which pkgmk; \
	 time pkgmk -r ${MANBINDIR} -d ${MEDIADEV} -f ${PROTOTYPE}; \
	 date; \
	)
	# 1> ${LOGFILE} 2>&1
	-@echo "$@: DONE Installable ${PKGNAME} package == `date`"


cleanlogs:
	-@echo "$@: Removing 'make' logfiles for ${PKGNAME} == `date`"
	@rm -f M.*
