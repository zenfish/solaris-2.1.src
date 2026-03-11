#
# @(#)Makefile	1.1 (Sun) 1/8/87 11:52:44
#

include ../../unix.Makefile

cpp-sun2 = -Dsun3
cpp-sun3 = -Dsun3
cpp-sun4 = -Dsun4
cpp-sun386 = -Dsun386
arch-sun3 = SUN3
arch-sun2 = SUN2
arch-sun4 = SUN4
arch-sun386 = SUN386
TARGET=$(arch$(TARGET_ARCH))
VROOT=../vroot
CPPFLAGS-3.4 = ${cpp${TARGET_ARCH}} -DSUNPRO -DNSE -I$(VROOT)
CPPFLAGS-4.0 = ${CPPFLAGS-3.4} -DSUN2=0 -DSUN3=1 -DSUN4=2 -DSUN386=3 -DTARGET=${TARGET}
CPPFLAGS = ${CPPFLAGS-${TARG_RELEASE}}

TYPE-sun2-3.4 = 3.4
TYPE-sun3-3.4 = 3.4
TYPE-sun4-3.4 = 3.4
TYPE-sun2-4.0 = 4.0
TYPE-sun3-4.0 = 4.0
TYPE-sun4-4.0 = 4.0
TYPE-sun386-4.0 = sun386-4.0
TYPE = ${TYPE${TARGET_ARCH}-${TARG_RELEASE}}

OBJS-3.4 = 3.4/ld.o 3.4/incl.o
OBJS-4.0 = 4.0/ld.o 4.0/incl.o 4.0/rtsetup.o 4.0/libfind.o 4.0/verscmp.o \
	4.0/vroot.o
OBJS-sun386-4.0 = sun386-4.0/ld.o sun386-4.0/incl.o sun386-4.0/rtsetup.o \
	sun386-4.0/libfind.o sun386-4.0/verscmp.o sun386-4.0/sgetl.o

OUTPUT_OPTION = -o $@

PROGRAM = ld

${PROGRAM}-3.4 := OBJS = ${OBJS-3.4}
${PROGRAM}-4.0 := OBJS = ${OBJS-4.0}
${PROGRAM}-sun386-4.0 := OBJS = ${OBJS-sun386-4.0}

${PROGRAM}: ${PROGRAM}-${TYPE}

${PROGRAM}-3.4 ${PROGRAM}-4.0 ${PROGRAM}-sun386-4.0: $${OBJS} ${VROOT}/vroot.a
	${CC} ${LDFLAGS} -o $@ ${OBJS} $(VROOT)/vroot.a

$(VROOT)/vroot.a:	FRC
	cd $(@D); $(MAKE) $(@F)
FRC:

DESTDIR =
INSDIR-3.4 = /bin
INSDIR-4.0 = /usr/bin
INSDIR = ${INSDIR-${TARG_RELEASE}}

install:	${PROGRAM}
	-mkdir ${DESTDIR}${INSDIR} && chown bin ${DESTDIR}${INSDIR} && \
                chmod 755 ${DESTDIR}${INSDIR}
	install -s ${PROGRAM}-${TYPE} ${DESTDIR}${INSDIR}/${PROGRAM}

rinstall:	${PROGRAM}
	-mkdir ${DESTDIR}${INSDIR} && chown bin ${DESTDIR}${INSDIR} && \
                chmod 755 ${DESTDIR}${INSDIR}
	install ${PROGRAM}-${TYPE} ${DESTDIR}${INSDIR}/${PROGRAM}

clean:	
	rm -f ${PROGRAM} ${OBJS-3.4} ${OBJS-4.0} ${OBJS-sun386-4.0} ${AUX}
