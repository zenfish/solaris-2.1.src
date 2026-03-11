#
# @(#)Makefile 1.4 92/05/29
#
TOUCH=touch -cf
CC=cc
LD=ld
AR=ar
RANLIB=ranlib
CHOWN=/etc/chown -f
MAKE=make
LINT=lint
#BUILD_STATIC = -Bstatic
BUILD_STATIC=
INCLUDE=        -I.
LIBS=
DESTDIR=${DESTDIR}

# passed in from upper level makefile for -g or -O optimization
OPTFLAG= -O
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

CFLAGS = ${OPTFLAG} -c
LDFLAGS = ${OPTFLAG}

HEADERFILES= cd_strings.h cdruninstall.h

CFILES= \
cdruninstall.c


OBJFILES= \
cdruninstall.o

HDRSALL=	${HEADERFILES}
SRCSALL=	$(CFILESALL) $(HDRSALL) Makefile
CMDS = cdruninstall

all: ${HDRSALL} ${OBJFILES} ${CMDS}

${OBJFILES}:  ${HDRSALL} $<
	${CC} ${CFLAGS} ${INCLUDE} $<

${CMDS}:  ${HDRSALL} ${OBJFILES}
	${CC} ${LDFLAGS} -o cdruninstall ${OBJFILES} ${BUILD_STATIC} ${LIBS}

strip::
	strip cdruninstall
	mcs -d cdruninstall
	mcs -a ${MCSSTRING} cdruninstall
		
install: 
	install -d ${DESTDIR}
	install -d ${DESTDIR}/bin
	install -m 0755 cdruninstall ${DESTDIR}/bin

clean::
	-rm -f core errs *.o *.BAK cdruninstall
