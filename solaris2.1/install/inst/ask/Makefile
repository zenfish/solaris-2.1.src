# Makefile for findcd 
#
#ident      ""@(#)Makefile 1.2 92/07/16 SMI"
#

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -g
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

CFILES= ask.c

CPPFLAGS=-Xa
CFLAGS=${OPTFLAG} ${CPPFLAGS} -c  
LDFLAGS= ${OPTFLAG}
LIBS=

CMD=ask

.KEEP_STATE:

OBJS=${CFILES:%.c=%.o}

all:	${CMD} 

${OBJS}: $< Makefile
	${CC} ${CFLAGS} $<

${CMD}: ${OBJS} Makefile
	@echo Linking program: $@
	${CC} ${LDFLAGS} -o $@ ${OBJS} ${LIBS}

strip::
	strip ${CMD}
	mcs -d ${CMD}
	mcs -a ${MCSSTRING} ${CMD}

clean::
	-rm -f core errs *.o *.BAK ${CMD}
