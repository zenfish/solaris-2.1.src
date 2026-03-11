#        Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.  
#        Sun considers its source code as an unpublished, proprietary
#        trade secret, and it is available only under strict license
#        provisions.  This copyright notice is placed here only to protect
#        Sun in the event the source is deemed a published work.  Dissassembly,
#        decompilation, or other means of reducing the object code to human
#        readable form is prohibited by the license agreement under which
#        this code is provided to the user or company in possession of this
#        copy.
#
#        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
#        Government is subject to restrictions as set forth in subparagraph 
#        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
#        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
#        NASA FAR Supplement.
#
#
# @(#)Makefile 1.3 92/06/17
#

CFILES= add_pkg.c		\
	client.c		\
	fileio.c		\
	get_usr_pathnames.c	\
	ibe_sm.c		\
	install_prod.c		\
	install_setup.c		\
	mount.c 		\
	print_results.c 	\
	sys_setup.c		\
	util.c

HDRS =  disk.h 		\
	structs.h	\
	functions.h

LIB = tinst_si.a

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -g

CPPFLAGS=-Xt 
CFLAGS=${OPTFLAG} ${CPPFLAGS} -c  
LDFLAGS= ${OPTFLAG}
INCLUDE=-I. -I../disk -I../ui
LIBS=-lnsl -lintl
LINTERR=lint_errors

OBJS=${CFILES:%.c=%.o}

LINTFILES=${CFILES:%.c=%.ln}

.KEEP_STATE: 

all: $(LIB)

$(LIB):	$(OBJS) 
	ar r $(LIB) $? 


${OBJS}: $< Makefile
	${CC} ${CFLAGS} ${INCLUDE} $<

strip:

lint:	${LINTFILES}
	${LINT.c} -m -x ${INCLUDE} ${LINTFILES} ${LIBS} > IBE.${LINTERR}

${LINTFILES}:
	@echo Running lint on ${@:%.ln=%.c} - See ${@:%.ln=%.${LINTERR}} for errors
	-@${LINT.c} -b -c ${INCLUDE} ${@:%.ln=%.c} > ${@:%.ln=%.${LINTERR}} 2>&1

# Create a message file for domain "install".
messages: $(CFILES) 
	@grep 'gettext' *.h | sed 's/#//' > tmp.c 
	@xgettext -s -d "install" $? tmp.c
	@rm -f tmp.c
 
# Create a message file with "translated" test strings.
# Turn the po file into an mo file ready for testing.
messages_test: $(CFILES) 
	@grep 'gettext' *.h | sed 's/#//' > tmp.c
	@xgettext -s -d "install" -mдтс $? tmp.c
	@msgfmt install.po
	@rm -f tmp.c


cleanlint::
	-rm *.ln *.${LINTERR}

clean::
	-rm -f core errs *.o *po *mo *.BAK *.ln *.${LINTERR} *.a

