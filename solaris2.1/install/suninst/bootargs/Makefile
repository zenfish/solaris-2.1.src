# Makefile for ttinstall 
#
#ident      "@(#)Makefile 1.2 92/06/17 SMI"
#
SHELL	= /bin/sh

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -g
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

CFILES= getbootargs.c

CPPFLAGS=-Xt
CFLAGS=${OPTFLAG} ${CPPFLAGS} -c  
LDFLAGS= ${OPTFLAG}

CMD=getbootargs

OBJS=${CFILES:%.c=%.o}

all:	${CMD} 

${OBJS}: $< Makefile
	${CC} ${CFLAGS} $<

${CMD}: ${OBJS} Makefile
	@echo Linking program: $@
	${CC} ${LDFLAGS} -o $@ ${OBJS}

messages:

messages_test:

strip::
	strip ${CMD}
	mcs -d ${CMD}
	mcs -a ${MCSSTRING} ${CMD}

clean::
	-rm -f core errs *.o *.BAK ${CMD}
