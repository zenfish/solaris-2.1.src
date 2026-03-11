#ifndef lint
#ident "@(#)Makefile 1.12 92/07/13"
#endif

PROGRAM = ttinstall

HDRS =  client.h \
	disk_ui.h \
	filesys.h \
	hash.h \
	install.h \
	software.h \
	tty_ui.h

SOURCES = client.c \
        disk_ui.c \
        environ.c \
	filesys.c \
        hash.c \
	install.c \
        menu.c \
	qinstall.c \
	sw_depend.c \
	sw_fileio.c \
	sw_locale.c \
	sw_ui.c \
	sw_util.c \
 	tty_util.c

DISK_LIB_DIR = \
	../disk

DISK_LIB = \
	disk.a

SI_LIB_DIR =\
	 ../ibe

SI_LIB = tinst_si.a

UI_LIB = tinst_ui.a

OBJFILES=$(SOURCES:%.c=%.o)

MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

# SVR4 - for compiling on 5.0
# REALLY_DO_INSTALL - for really performing install
# DISKDEBUG - includes status messages about interface file

GENERIC_CFLAGS = -Xa -DSVR4 -DREALLY_DO_INSTALL

# Compiler flags.

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -g

CFLAGS += ${OPTFLAG} -c $(GENERIC_CFLAGS)
LDFLAGS += 
LDLIBS +=  -lcurses -ltermcap -lintl -lnsl -ladm -lkvm -lelf
INCLUDES += -I$(DISK_LIB_DIR) -I$(SI_LIB_DIR)
MCS=mcs

LIBS += $(UI_LIB) \
	$(SI_LIB_DIR)/$(SI_LIB) \
	$(DISK_LIB_DIR)/$(DISK_LIB)

.KEEP_STATE:

all: $(PROGRAM)

strip::
	strip $(PROGRAM)
	mcs -d $(PROGRAM)
	mcs -a ${MCSSTRING} $(PROGRAM)
	strip buildtoc
	mcs -d buildtoc
	mcs -a ${MCSSTRING} buildtoc

$(PROGRAM):	main.o $(LIBS)
		$(CC) ${LDFLAGS} -o $(PROGRAM) main.o $(LIBS) $(LDLIBS) 

main.o:	main.c $(HDRS)
	$(CC) ${CFLAGS} $(INCLUDES) $<

buildtoc:	buildtoc.o $(LIBS)
	$(CC) ${LDFLAGS} -o buildtoc buildtoc.o $(LIBS) $(LDLIBS)

buildtoc.o:	buildtoc.c
		$(CC) ${CFLAGS} $(INCLUDES) $<

$(UI_LIB): $(OBJFILES)
	ar r $(UI_LIB) $?

$(OBJFILES):  $(HDRS) $<
	$(CC) ${CFLAGS} $(INCLUDES) $<

lint:   $(LINTFILES)
	$(LINT.c) $(INCLUDES) $(LINTFILES) 

# Create a message file for domain "install".
messages: $(SOURCES) $(HDRS)
	@egrep '#define.*gettext' $? | sed 's/#//' > tmp.c
	@xgettext -c "I18N" -d install tmp.c
	@rm -f tmp.c

# Create a message file with "translated" test strings.
# Turn the po file into an mo file ready for testing.
messages_test:	$(SOURCES) $(HDRS)
	@egrep '#define.*gettext' $? | sed 's/#//' > tmp.c
	@xgettext -c "I18N" -d install -mдтс tmp.c
	@msgfmt install.po
	@rm -f tmp.c

$(LINTFILES):
	@echo Running lint on $(@:%.ln=%.c) - See $(@:%.ln=%.$(LINTERR)) for errors         
	-@$(LINT.c) $(INCLUDES) $(@:%.ln=%.c) > $(@:%.ln=%.$(LINTERR)) 2>&1

clean::
	-rm -f core errs *.o *.BAK *.$(LINTERR) *.ln $(PROGRAM) $(UI_LIB) \
	*.mo *~ *% .*~ .*%

