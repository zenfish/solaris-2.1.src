#ident   "@(#)Makefile 1.9 92/09/15 SMI"
# @(#)Makefile - Disk library makefile

LIB = disk.a
CFILES= disk.c \
	disk_util.c \
	disk_dflt.c \
	disk_exist.c \
	disk_chk.c \
	find_disk.c \
	label_disk.c \
	load_disk.c \
	newfs_disk.c

HDRS=	disk.h disk_def.h

CPPFLAGS=-Xa

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -g -DNONEWFS -DDEBUG

CFLAGS= ${OPTFLAG} -c ${CPPFLAGS}
LINTERR=lint_errors

OBJS=${CFILES:%.c=%.o}
LINTFILES=${CFILES:%.c=%.ln}

.KEEP_STATE:

all: ${HDRS} ${LIB}

tst: all dtest.o
	cc -g -o tst dtest.o disk.a -ladm -lintl -lkvm -lelf

main: all dmain.o
	cc -g -o tst dmain.o disk.a -ladm

strip:

lint:  ${CFILES}
	lint ${CFILES} >li

${LIB}: ${OBJS}
	ar r $(LIB) $?

${OBJS}: Makefile $<
	${CC} ${CFLAGS} $<

# Create a message file for domain "install".
messages: $(CFILES) 
	@xgettext -s -d "install" $? 
 
# Create a message file with "translated" test strings.
# Turn the po file into an mo file ready for testing.
messages_test: $(CFILES) 
	@xgettext -s -d "install" -mдтс $? 
	@msgfmt install.po

cleanlint::
	-rm *.ln *.${LINTERR}

clean::
	-rm -f core errs *.o *po *mo *.BAK *.ln *.${LINTERR} ${LIB}
