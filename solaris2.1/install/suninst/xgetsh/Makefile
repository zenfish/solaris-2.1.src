#
# @(#)Makefile 1.1 92/06/16
#

PROGRAM = xgetsh
CFILES= xgetsh.c

CPPFLAGS=-Xt -xsb

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -g 

CFLAGS= ${OPTFLAG} -c ${CPPFLAGS}
LINTERR=lint_errors

OBJS=${CFILES:%.c=%.o}
LINTFILES=${CFILES:%.c=%.ln}

.KEEP_STATE:

all: ${PROGRAM} 

${PROGRAM}: ${OBJS}
	cc -g -o xgetsh xgetsh.o 

lint:  ${CFILES}
	lint ${CFILES} >li

${OBJS}: Makefile $<
	${CC} ${CFLAGS} $<

cleanlint::
	-rm *.ln *.${LINTERR}

clean::
	-rm -f core errs *.o *.BAK *.ln *.${LINTERR} ${PROGRAM}
