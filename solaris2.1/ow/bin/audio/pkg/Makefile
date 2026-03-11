APPLSRCDIR=	..
APPLBINDIR=	../proto-${ARCH}
PKGINFODIR=	${APPLSRCDIR}/pkg
PKGNAME=	`fgrep PKG ${PKGINFODIR}/pkginfo | awk -f= '{print $$2}'`
PROTOTEMP=	${PKGINFODIR}/prototype.tmp
PROTOTMPLT=	${PKGINFODIR}/audio.proto.tmplt
PROTOTYPE=	${PKGINFODIR}/prototype
SPOOLDEV=	${PKGINFODIR}/package
MEDIADEV=	ctape1

pkgproto: ${APPLBINDIR}
	-@echo "$@: START Creating ${PKGNAME} prototype file == `date`"
	@(cd ${APPLBINDIR}; \
	  echo "=== Working in `pwd`"; \
	  cp ${PROTOTMPLT} ${PROTOTEMP}; chmod +w ${PROTOTEMP}; \
	  find . -print \
	  | pkgproto \
	  >> ${PROTOTEMP}; \
	  date; \
	)

spoolpkg: pkgproto
	-@echo "$@: START Spooling ${PKGNAME} package == `date`"
	@(cd ${PKGINFODIR}; \
	  install -d ${SPOOLDEV}; \
	  echo "=== Working in `pwd` ==="; \
	  time pkgmk -r ${APPLBINDIR} -d ${SPOOLDEV} -f ${PROTOTYPE}; \
	  date; \
	)

mediapkg: pkgproto
	-@echo "$@: START Installable ${PKGNAME} package == `date`"
	@(echo "$@: Erasing media"; mt -f ${MEDIADEV} erase; \
	  cd ${PKGINFODIR}; \
	  echo "=== Working in `pwd` ==="; \
	  time pkgmk -r ${APPLBINDIR} -d ${MEDIADEV} -f ${PROTOTYPE}; \
	  date; \
	)
