#
# @(#)Makefile	2.29 29 Oct 1991 Copyright 1990 Sun Microsystems, Inc.
#

CMDS         = binder 
HDRSALL      = binder.h binder_ui.h binder_tt.h binder_ce.h props.h
CFILESALL    = binder_ui.c binder_tt.c binder_ce.c props.c dragdrop.c binder.c
OBJFILES     = $(CFILESALL:.c=.o)
ICONS        = binder.icon binder.mask.icon 
MANSECT      = 1

#
# Needed by Makefile.master
#
INFOFILE = binder.info

#
# Make sure 'all' target is before Makefile.master
#
all: ${CMDS}


CE_DIR=../ce
#CE_DIR=$(DESTDIR)/lib

PATH_TO_SUBROOT=../..
include ${PATH_TO_SUBROOT}/Makefile.master
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = binder.message

CC = $(ACC)

#
# ToolTalk flags
#
CFLAGS += -DTOOLTALK
MY_LIBS += -ltt

#
# CE flags
#
CFLAGS    += -I$(CE_DIR)
MY_LIBS   += -L$(CE_DIR) -lce -ldl

.KEEP_STATE:


.c.o:
	${CC} $(CFLAGS_NOT_ROI_DATA) -c $<

objsall:  ${OBJFILES}

gprof:: ${MERGE_GPROFFILES}
	${MAKE} ${MFLAGS} ${COMMONFLAGS} gprof \
	
lint::	${CFILESALL}
	${MAKE} ${MFLAGS} ${COMMONFLAGS} lint \

${CMDS}:  ${HDRSALL} ${ICONS} ${OBJFILES}
	${CC} ${LDFLAGS} ${CFLAGS_NOT_ROI_DATA} \
	${DBX} -o $@ ${OBJFILES} ${MY_LIBS} ${LIBS}

fast_install: install_bins

install:: install_bins install_sources install_subdir_info install_man strings_single_domain

install_man:: binder.1 
	if [ ! -d ${MANDIR}/man${MANSECT} ]; then \
		mkdir -p ${MANDIR}/man${MANSECT}; \
	fi
	install -m 644 binder.1 ${MANDIR}/man${MANSECT}/binder.${MANSECT}


install_sources: ${CFILES_USER} ${HDRSALL}
 
tar:
	echo You will want to have an empty directory that you are taring to!
	tar fc - . | rsh ${DESTMACH} \
		"cd ${DESTDIR}${SRCDIR};tar xpBf -"

clean::
	rm -f $(CMDS) *.o *.pg core 
	sccs clean ;

tags::	$(CFILESALL)
	${CTAGS} $(CFILESALL);


