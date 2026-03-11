#
# @(#)Makefile 2.78 - 92/09/02 SMI; Copyright (c) 1990 by Sun Microsystems, Inc.
#

EXTERN_HDRS= MAILHDRS

HDRS= def.h glob.h glob_mail.h graphics.h instrument.h local.h \
	select.h tool.h attach.h mle.h debug.h mail_version.h \
	header.h tooltalk.h editor.h

CFILESALL = \
	main.c \
	tool.c \
	tool_support.c \
	create_panels.c \
	selection.c \
	selreply.c \
	cmds.c \
	delete_log.c \
	msort.c \
	generate_menus.c \
	reply.c \
	editor.c \
	attach_panel.c \
	attach_canvas.c \
	attach_list.c \
	attach_ce.c \
	mail.c \
	subr.c \
	props.c \
	header_selection.c \
	view.c \
	undelete.c \
	vacation_ifc.c \
	template.c \
	folder_menu.c \
	graphics.c \
	instrument.c \
	filelist.c \
	buttons.c \
	tooltalk.c \
	tooltalk_send.c \
	buffer.c \
	mailcmds.c lex.c cmdtab.c

ICONS = \
	compose.icon \
	empty_letter.icon \
	nomail.icon \
	nomail.mask.icon \
	emptymail.icon \
	dead.icon \
	mail.icon \
	reply.icon \
	copyletter.cursor \
	copyletters.cursor \
	moveletter.cursor \
	moveletters.cursor \
	document.cursor \
	compose.mask.icon \
	dead.mask.icon \
	empty_letter.mask.icon \
	mail.mask.icon \
	emptymail.mask.icon \
	reply.mask.icon \
	document.icon \
	application.icon \
	folder.glyph \
	mbox.glyph

CMDS=	mailtool
BINARY=	mailtool
MANSECT=1

INFOFILE= mailtool.info
HDRSALL=$(HDRS)
SRCSALL=$(CFILESALL) $(HDRSALL) ${ICONS} Makefile
USE_IMAGES=

ARCH=${TARGET_ARCH:-%=%}

OBJFILES = $(CFILESALL:%.c=${ARCH}/%.o)

all: $(CMDS)

PATH_TO_SUBROOT=../..
include ${PATH_TO_SUBROOT}/Makefile.master
include ${PATH_TO_SUBROOT}/Makefile.reorder
MAILLIBDIR= ../maillib/${ARCH}${BUILD_TYPE}
MAILLIB= ${MAILLIBDIR}/libmail.a
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = mailtool.text

#
# Required by Makefile.reorder
#
LIB_TOOL = ${DEBUG_LIBS} -L${MAILLIBDIR} -lmail -lm

mailtool-sym := LIB_TOOL:sh += if [ -f libxview_d.a ];then echo libxview_d.a;fi
mailtool-sym := CFLAGS += -DDEBUG

MYLIBS = $(LIB_TOOL) -lce -ldl

MAILTOOL_CFLAGS= $(INSTRUMENT) $(MAIL_DEBUG)

#
# Uncomment these lines to access the local aliases in compose window
#MAILTOOL_CFLAGS += -DCOMPOSE_ADDR

#
# Uncomment this line and the above 2 lines to get tooltalk locking
#
CFLAGS += -DTOOLTALK_LOCK

.KEEP_STATE:


all-reorder: ${RBIN}

#${ARCH}/%.o: %.c; ${ACC} ${CFLAGS_NOT_ROI_DATA} ${MAILTOOL_CFLAGS} -c $< -o $@
#${OBJFILES}: ${ARCH}
#${ARCH}:; ?mkdir ${ARCH}

#
# 9 Jan 90, katin <-- blame me for what follows...
#
# actually make the mailtool program.  We do a horrible, but terribly
# useful hack after compiling the program -- we get the compile machine
# and date, and then try and assign this info to a string within
# mailtool.  We use adb to assign the string, and therefore have to
# massage the string to what adb can handle (basically integers...)
#
# so, we assign the result to mt_compiletime (that is the first
# echo; we take the output from hostname and date and strip off
# newlines and pipe the result through od -x.  We then strip
# off the first word of OD output (which is the octal offset),
# strip off newlines again, and add a single newline at the end.
#
# we then pipe the entire bundle through adb -w...
#
# the only place this is used is in the output of the "mailtool -v" command.
#
${CMDS}: ${ICONS} ${OBJFILES} $${MAILLIB}
	${ACC} ${LDFLAGS} ${CFLAGS_NOT_ROI_DATA} -o $@ ${OBJFILES} \
		${MYLIBS} ${LIBS}

	if [ `uname -r | grep '^4' || exit 0` ];then\
		echo "$@: assigning compilation time and host" ; \
		((echo "mt_compiletime?w" ; \
		((hostname ; date) | tr '\12' ' ' | od -x | sed "s/^[^ ]*//")) \
		| tr '\12' ' '; echo "" ) | adb -w $@ > /dev/null; \
	else \
		echo "$@: not assigning compilation time and host -- wrong OS";\
	fi

clean clean-reorder:
	-rm -f core errs *.o *% *~ tags TAGS *.BAK mailtool *.pg *.ce
	-rm -rf ${ARCH}

install_common: install_subdir_info install_man mailtool.types.ce strings_single_domain
	CEPATH=${DESTDIR}/lib/cetables; export CEPATH; \
		${CE_DB_MERGE} network -from_ascii mailtool.types.ce

install: install_normal_bins install_common
install-reorder: install_reorder_bins install_common

install_h:	

install_sources:

install_man:: mailtool.1
	if [ ! -d ${MANDIR}/man${MANSECT} ]; then \
		mkdir -p ${MANDIR}/man${MANSECT}; \
	fi
	install -m 644 mailtool.1 ${MANDIR}/man${MANSECT}/mailtool.${MANSECT}


tags:   ${CFILESALL}
	ctags -w ${CFILESALL}

etags:	${CFILESALL}
	etags -w ${CFILESALL}

$(BIN): ../maillib/$(ARCH)/libmail.a
$(GBIN): ../maillib/$(ARCH)-g/libmail.a
$(RBIN): ../maillib/$(ARCH)-r/libmail.a
$(PGBIN): ../maillib/$(ARCH)-pg/libmail.a

../maillib/$(ARCH)/libmail.a: FRC
	cd ../maillib ; make ${ARCH}/libmail.a
../maillib/$(ARCH)-r/libmail.a: FRC
	cd ../maillib ; make ${ARCH}-r/libmail.a
../maillib/$(ARCH)-g/libmail.a: FRC
	cd ../maillib ; make ${ARCH}-g/libmail.a
../maillib/$(ARCH)-pg/libmail.a: FRC
	cd ../maillib ; make ${ARCH}-pg/libmail.a

#
# Merge the mailtool tooltalk types file into the CE database.  This assumes
# that tooltalk and ce have been built first.
#
mailtool.types.ce:  mailtool.types
	${TT_TYPE_COMP} mailtool.types

FRC:
.INIT: ${HDRS} ${ICONS} ${EXTERN_HDRS}
MAILHDRS:; @cd ../maillib; make .INIT
