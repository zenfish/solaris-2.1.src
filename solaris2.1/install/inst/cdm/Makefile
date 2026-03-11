#
# @(#)Makefile 1.24 92/05/29
#

# passed in from upper level makefile for -g or -O optimization
OPTFLAG= -O
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

CC 	= cc
LDFLAGS = ${OPTFLAG}

# Include xpg lib only for internationalization
# LIBFLAGS = -L/usr/xpg2lib -lxpg

CFLAGS = ${OPTFLAG} -c -DSVR4 -Xt
#TARGET 	= -target sun4

OBJECTS = cli_main.o cli_prompt.o cli_actions.o cli_util.o\
	instb_application.o instb_category.o instb_directory.o \
	instb_space.o instb_util.o instb_info_file.o instb_stubs.o

HFILES = cli_defs.h cli_strings.h cli_menu.h instb_app.h instb_category.h \
	instb_defs.h instb_errs.h instb_extern.h \
	instb_info_file.h instb_types.h

cdm:	$(OBJECTS) 
	$(CC) ${LDFLAGS} $(OBJECTS) $(LIBFLAGS)  -o cdm

strip::
	strip cdm
	mcs -d cdm
	mcs -a ${MCSSTRING} cdm

cli_main.o: $(HFILES)
	$(CC) $(CFLAGS) $(TARGET) cli_main.c -o cli_main.o
cli_prompt.o: $(HFILES)
	$(CC) $(CFLAGS) $(TARGET) cli_prompt.c -o cli_prompt.o
cli_actions.o: $(HFILES)
	$(CC) $(CFLAGS) $(TARGET) cli_actions.c -o cli_actions.o
cli_util.o: $(HFILES)
	$(CC) $(CFLAGS) $(TARGET) cli_util.c -o cli_util.o

instb_application.o: $(HFILES)
	$(CC) $(CFLAGS) $(TARGET) instb_application.c -o instb_application.o
instb_category.o: $(HFILES)
	$(CC) $(CFLAGS) $(TARGET) instb_category.c -o instb_category.o
instb_directory.o: $(HFILES)
	$(CC) $(CFLAGS) $(TARGET) instb_directory.c -o instb_directory.o
instb_space.o: $(HFILES)
	$(CC) $(CFLAGS) $(TARGET) instb_space.c -o instb_space.o
instb_util.o: $(HFILES)
	$(CC) $(CFLAGS) $(TARGET) instb_util.c -o instb_util.o
instb_info_file.o: $(HFILES)
	$(CC) $(CFLAGS) $(TARGET) instb_info_file.c -o instb_info_file.o
instb_stubs.o: $(HFILES)
	$(CC) $(CFLAGS) $(TARGET) instb_stubs.c -o instb_stubs.o

clean::
	-rm -f core errs *.o *.BAK cdm

install:
	install -d ${DESTDIR}
	install -m 0755 cdm ${DESTDIR}
