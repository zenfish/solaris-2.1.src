


# For SunOS/svr4 5.0,  install sccs in /usr/ccs/bin and helpfiles in lib.
install:= ENVPARAMS=MAKE="${MAKE} -${MAKEFLAGS}" INSDIR=${DESTDIR}/usr/ccs/bin HELPLIB=${DESTDIR}/usr/ccs/lib/help   \
# For Code Manager, just install "get" in ${DESTDIR}/bin
install_codemgr:= ENVPARAMS=MAKE="${MAKE} -${MAKEFLAGS}" INSDIR=${DESTDIR} \
	HELPLIB=${DESTDIR}/lib/help

all clean: FRC
	cd sccs; ${MAKE} -${MAKEFLAGS} ${ENVPARAMS}  $@

install rinstall: FRC
	cd sccs; ${MAKE} -${MAKEFLAGS} ${ENVPARAMS}  $@

install_codemgr: FRC
	cd sccs; ${MAKE} -${MAKEFLAGS} ${ENVPARAMS}  $@

get_only: FRC
	cd sccs; ${MAKE} -${MAKEFLAGS} ${ENVPARAMS}  $@

FRC:
