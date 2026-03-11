# 
# @(#)Makefile	2.10 31 Oct 1991
#
# Tapetool Makefile
#
# Copyright (c) 1989-1991 Sun Microsystems, Inc.
# All Rights Reserved.
#

HDRS=
CFILESALL=  tapetool.c dragdrop.c
OBJFILES=tapetool.o dragdrop.o
NO_MAIN_OBJS= tapetool.o dragdrop.o

ICONS= app_list.icon box.icon doc_list.icon folder_list.icon \
	tapetool.full.icon tapetool.icon tapetool.mask.icon source.icon \
	busy.source.icon
MANSECT= 1

CMDS=	tapetool

INFOFILE= tapetool.info
HDRSALL=$(HDRS)
SRCSALL=$(CFILESALL) $(HDRSALL) ${ICONS} Makefile
USE_IMAGES=
#
# Make sure 'all' target is before Makefile.master
#
all: ${HDRSALL} ${ICONS} ${OBJFILES} ${CMDS}

PATH_TO_SUBROOT=../..
include ${PATH_TO_SUBROOT}/Makefile.master
include ${PATH_TO_SUBROOT}/Makefile.reorder
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = tapetool.message 

CC = $(ACC)

.KEEP_STATE:

.c.o:	
	${CC} ${CFLAGS_NOT_ROI_DATA}  -c $<


objsall:: ${OBJFILES}

objsall::
	${AR} uvl ../../${MERGE_LIB} ${OBJFILES}

${CMDS}: ${ICONS} ${HDRS} ${CFILESALL} ${OBJFILES}
	${CC} ${LDFLAGS} ${CFLAGS_NOT_ROI_DATA}  -DSTANDALONE -o tapetool ${OBJFILES} ${LIBS}

tapetool.o: tapetool.c
	${CC} ${CFLAGS_NOT_ROI_DATA} -c tapetool.c

clean:	
	rm -f core errs *.o *% *.BAK tapetool *.pg
	sccs clean

install:: install_bins install_subdir_info install_man strings_single_domain

install_h:	

install_sources:


tags:   ${CFILESALL}
	ctags -w ${CFILESALL}

FRC:
# non-existent so always younger

depend:
	make_depend -I${INCLUDE} ${CFILESALL}

install_man:: tapetool.1
	-@if [ ! -d ${MANDIR}/man${MANSECT} ]; then \
		mkdir -p ${MANDIR}/man${MANSECT}; \
	fi
	-@install -m 644 tapetool.1 ${MANDIR}/man${MANSECT}/tapetool.${MANSECT}
