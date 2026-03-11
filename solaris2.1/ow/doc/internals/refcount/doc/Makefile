#
# @(#)Makefile	1.1 8/9/90
# build and print refcounting document
#

DOCFILES=	top \
		intro \
		datums \
		rep \
		manip \
		cconv \
		crefc \
		psrefc \
		debug

TARGETDOC=	top.dit

TOOLDIR= 	/usr/doctools/bin

all: doc print

doc: ${DOCFILES}
	soelim top | tbl | ${TOOLDIR}/troff -Tlw -t -rF1 -ms > ${TARGETDOC}

print: ${TARGETDOC}
	${TOOLDIR}/ditprint ${TARGETDOC}
