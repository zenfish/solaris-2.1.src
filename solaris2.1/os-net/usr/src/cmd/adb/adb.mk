#
#ident	"@(#)adb.mk	1.14	92/07/22 SMI"
#

ROOT=
DESTDIR=${ROOT}/usr/bin
MAKECOMMON= common/MakeCommon

all: adb

adb: ${MAKECOMMON} FRC
	cd sparc; $(MAKE) -f sparc.mk ${MFLAGS} CC="${CC}" AS="${AS}"

install: FRC
	cd sparc; $(MAKE) -f sparc.mk ${MFLAGS} CC="${CC}" AS="${AS}" DESTDIR=${DESTDIR} install

clean: ${MAKECOMMON}
	cd sparc; $(MAKE) -f sparc.mk ${MFLAGS} clean

clobber: ${MAKECOMMON}
	cd sparc; $(MAKE) -f sparc.mk ${MFLAGS} clobber

FRC:
