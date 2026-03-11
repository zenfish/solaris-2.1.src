#ident "@(#)Makefile 1.4 92/06/16"

CFILES= parse.c \
	space.c \
	main.c 

CHKFILES= pf_check.c 

HDRS = profile.h

LIBS = ../ui/tinst_ui.a ../ibe/tinst_si.a ../disk/disk.a

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -g

CPPFLAGS=-Xt 
CFLAGS=${OPTFLAG} ${CPPFLAGS} -c  
LDFLAGS= ${OPTFLAG}
INCLUDE=-I. -I../disk -I../ui -I../ibe
LDLIBS= -lcurses -ltermcap -lnsl -lintl -ladm -lkvm -lelf
LINTERR=lint_errors
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

PROGRAM=pfinstall
CHKPROG=pfcheck
OBJS=${CFILES:%.c=%.o}
CHKOBJS=${CHKFILES:%.c=%.o}

LINTFILES=${CFILES:%.c=%.ln} ${CHKFILES:%.c=%.ln}
MCS=mcs

.KEEP_STATE: 

all: $(PROGRAM) $(CHKPROG)

strip::
	strip $(PROGRAM)
	mcs -d $(PROGRAM)
	mcs -a ${MCSSTRING} $(PROGRAM)

$(PROGRAM):	$(OBJS) $(LIBS)
		$(CC) ${LDFLAGS} -o $(PROGRAM) $(OBJS) $(LIBS) $(LDLIBS) 

$(CHKPROG):	$(CHKOBJS) $(LIBS)
		$(CC) ${LDFLAGS} -o $(CHKPROG) $(CHKOBJS) $(LIBS) $(LDLIBS) 

${OBJS}: $< Makefile
	${CC} ${CFLAGS} ${INCLUDE} $<

${CHKOBJS}: $< Makefile
	${CC} ${CFLAGS} ${INCLUDE} $<

lint:	${LINTFILES}
	${LINT.c} -m -x ${INCLUDE} ${LINTFILES} ${LIBS} > IBE.${LINTERR}

${LINTFILES}:
	@echo Running lint on ${@:%.ln=%.c} - See ${@:%.ln=%.${LINTERR}} for errors
	-@${LINT.c} -b -c ${INCLUDE} ${@:%.ln=%.c} > ${@:%.ln=%.${LINTERR}} 2>&1

# Create a message file for domain "install".
messages: $(SOURCES) $(HDRS)
	@egrep '#define.*gettext' $? | sed 's/#//' > tmp.c
	@xgettext -c "I18N" -d install *.c
	@rm -f tmp.c

# Create a message file with "translated" test strings.
# Turn the po file into an mo file ready for testing.
messages_test:	$(SOURCES) $(HDRS)
	@egrep '#define.*gettext' $? | sed 's/#//' > tmp.c
	@xgettext -c "I18N" -d install -mдтс *.c
	@msgfmt install.po
	@rm -f tmp.c

cleanlint::
	-rm *.ln *.${LINTERR}

clean::
	-rm -f core errs *.o *po *mo *.BAK *.ln *.${LINTERR} *.a pfinstall

