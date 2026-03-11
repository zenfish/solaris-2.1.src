
# @(#)Makefile 1.3 87/07/23 SMI;
#
.KEEP_STATE:

include ../unix.Makefile

HEADERS = 
CPPFLAGS = ${HEADERS}
OPT = -O
LDFLAGS = ${DBX}
CFLAGS = ${OPT${DBX}} ${DBX}
LINTFLAGS = -Nbuxz

SUBDIR-4.0 = compile comp.int ld cpp make
SUBDIR-4.1 = comp.int make
SUBDIR-5.0 = make
SUBDIR = ${SUBDIR-${TARGET_RELEASE}}
RSUBDIR = comp.int make

CLNDIR = ${SUBDIR} vroot 
LINTDIR =
LINTS =

MAKE-4.1 = /bin/make CC="${CC}" AS="${AS}" CPP="${CPP}" DBX="${DBX}" ${MFLAGS}
MAKE-5.0 = /usr/ccs/bin/make CC="${CC}" AS="${AS}" CPP="${CPP}" DBX="${DBX}" ${MFLAGS}
MAKE = ${MAKE-${TARGET_RELEASE}}

INSTALL-4.1 = install
INSTALL-5.0 = os_install
INSTALL = ${INSTALL-TARGET_RELEASE}}


#
# Default rule for building commands that consists of one
# .c source file.
#
.c:
	${CC} ${CFLAGS} ${CPPFLAGS} -o $@ $<

all:	all_nested

all_nested:
	@for i in ${SUBDIR}; do \
		echo "(cd $$i; ${MAKE};)"; \
		(cd $$i; ${MAKE}); \
	done

lint:	lint_local lint_nested

lint_local: ${LINTS}
	@for i in ${LINTS}; do \
		echo "${LINT.c} $$i"; \
		${LINT.c} $$i ; \
	done

lint_nested:
	@for i in ${LINTDIR}; do \
		echo "(cd $$i; make lint)"; \
		(cd $$i; make lint); \
	done

clean:
	@for i in ${CLNDIR}; do \
		echo "(cd $$i; ${MAKE} clean)"; \
		(cd $$i; ${MAKE} clean); \
	done

install os_install:	install_nested
rinstall:       rinstall_nested

install_nested: FRC
	@for i in ${SUBDIR}; do \
		echo "(cd $$i; ${MAKE} DESTDIR=${DESTDIR} ${INSTALL})"; \
		(cd $$i; ${MAKE} DESTDIR=${DESTDIR} install); \
	done

rinstall_nested: FRC
	@for i in ${RSUBDIR}; do \
		echo "(cd $$i; ${MAKE} DESTDIR=${DESTDIR} rinstall)"; \
		(cd $$i; ${MAKE} DESTDIR=${DESTDIR} rinstall); \
	done


FRC:
