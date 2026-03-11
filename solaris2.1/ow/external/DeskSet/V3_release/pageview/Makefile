#
# @(#)Makefile 1.41 91/10/29 SMI
# Makefile - pageview

#
# Copyright (c) 1990 by Sun Microsystems Inc. - All Rights Reserved
#
#
#

PAGEVIEW_HDRS=tags.h emulator.h pageview.h patchlevel.h
HDRS=tags.h emulator.h pageview.h patchlevel.h
PAGEVIEW_CFILESALL=edit.c file.c pageview.c parser.c print.c props.c xv.c 
CFILESALL=edit.c file.c pageview.c parser.c print.c props.c xv.c \
	  dragdrop.c tooltalk.c
PAGEVIEW_OBJFILES=edit.o file.o pageview.o parser.o print.o props.o xv.o \
	 dragdrop.o tooltalk.o
PAGEVIEW_TYPES=pageview.types
#NO_MAIN_OBJS=edit.o file.o parser.o print.o props.o xv.o dragdrop.o tooltalk.o

ICONS= ps.icon psmask.icon dupedoc_drag.icon dupedoc_drop.icon
GPROFLIST=gprof.list
MANSECT= 1

CMDS=	fixframe fixinterleaf 
BINARY= pageview
REORDER = pageview-reorder

SVR4_CPS= PATH="$${PATH}:${DESTDIR}/bin" ; export PATH; cps -o macros
XFP_CPS= PATH="$${PATH}:${DESTDIR}/bin" ; export PATH; cps -o macros
SUNOS_CPS= PATH="$${PATH}:${DESTDIR}/bin" ; export PATH; cps -o macros
JLE_CPS= $(SUNDAEHOME)/bin/cps -o macros
CPS = $($(TARG_SYS)_CPS)

INFOFILE= pageview.info
#HDRSALL=$(HDRS)
#SRCSALL=$(CFILESALL) $(HDRSALL) ${ICONS} 
LIB_TOOL=-lcps -ltt
PAGEVIEW_LIBSALL=-lcps -ltt $(LIBS)
#PAGEVIEW_LIBSALL=-lcps $(LIBS) 
USE_IMAGES=

FIXFRAME_CFILESALL=fixframe.c
FIXFRAME_OBJFILES=fixframe.o

FIXINTERLEAF_CFILESALL=fixinterleaf.c
FIXINTERLEAF_OBJFILES=fixinterleaf.o

FIX_LIBSALL=$(LIBS)

TT_TYPE_COMP=../tooltalk/src/type_comp/tt_type_comp 
CE_DB_MERGE=../ce/ce_db_merge
PATH_TO_SUBROOT=../..

.KEEP_STATE:

all: ${CMDS} $(BINARY) pageview.types.ce
all-reorder: $(REORDER) $(CMDS) pageview.types.ce

include ${PATH_TO_SUBROOT}/Makefile.master
include ${PATH_TO_SUBROOT}/Makefile.reorder
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = pageview.error pageview.label pageview.message

#CC = $(ACC)

.c.o:	
	${ACC} ${CFLAGS_NOT_ROI_DATA}  -c $<

objsall:: ${OBJFILES}

objsall::
	${AR} uvl ../../${MERGE_LIB} ${OBJFILES}

#gprof:: ${GPROFFILESALL}
#	${AR} uvl ../../${GPROF_MERGE_LIB} ${GPROFFILESALL}

standalone:       ${OBJFILES} 
	${CC} ${CFLAGS_NOT_ROI_DATA}  -DSTANDALONE -o pageview ${OBJFILES} ${LIBSALL}
	echo ""

#${CMDS}: ${ICONS} ${HDRS} ${CFILESALL} ${OBJFILES}
#pageview: ${ICONS} ${PAGEVIEW_HDRS} ${PAGEVIEW_CFILESALL} ${PAGEVIEW_OBJFILES} \
#	  ${PAGEVIEW_TYPES}

pageview-reorder: $(GPROFLIST) 

pageview: ${ICONS} ${PAGEVIEW_HDRS} ${PAGEVIEW_OBJFILES}
	${ACC} ${LDFLAGS} ${CFLAGS_NOT_ROI_DATA} -DSTANDALONE -o $@ ${PAGEVIEW_OBJFILES} ${PAGEVIEW_LIBSALL}

fixframe: ${FIXFRAME_CFILESALL} ${FIXFRAME_OBJFILES}
	${ACC} ${LDFLAGS} ${CFLAGS_NOT_ROI_DATA} -DSTANDALONE -o $@ ${FIXFRAME_OBJFILES} ${FIX_LIBSALL}

fixinterleaf: ${FIXINTERLEAF_CFILESALL} ${FIXINTERLEAF_OBJFILES}
	${ACC} ${LDFLAGS} ${CFLAGS_NOT_ROI_DATA} -DSTANDALONE -o $@ ${FIXINTERLEAF_OBJFILES} ${FIX_LIBSALL}

pageview.types.ce: ${PAGEVIEW_TYPES} 
	${TT_TYPE_COMP} pageview.types 
#	CEPATH=../ce ; export CEPATH ; ${CE_DB_MERGE} network -from_ascii pageview.types.ce 
	
clean:	
	-rm -f core errs *.o *% *.BAK $(CMDS) $(BINARY) *.pg *.ce *.h
	sccs clean

clean-reorder:	subdir_clean
	-rm -f core errs *.o *% *.BAK *.pg *.ce *.r1 *.r2 $(REORDER) $(CMDS) *.h
	sccs clean


install_common: install_bins install_subdir_info install_man install_types strings_multi_domain

install: install_normal_bins install_common

install-reorder:: install_reorder_bins install_common

install_h:	

install_sources:


tags:   ${CFILESALL}
	ctags -w ${CFILESALL}

FRC:
# non-existent so always younger

depend:
	make_depend -I${INCLUDE} ${CFILESALL}

install_man:: pageview.1 fixframe.1 fixinterleaf.1
	-@if [ ! -d ${MANDIR}/man${MANSECT} ]; then \
		mkdir -p ${MANDIR}/man${MANSECT}; \
	fi
	-@install -m 644 pageview.1 ${MANDIR}/man${MANSECT}/pageview.${MANSECT}
	-@install -m 644 fixframe.1 ${MANDIR}/man${MANSECT}/fixframe.${MANSECT}
	-@install -m 644 fixinterleaf.1 ${MANDIR}/man${MANSECT}/fixinterleaf.${MANSECT}

install_types:: pageview.types.ce
	CEPATH=${DESTDIR}/lib/cetables; export CEPATH; \
	${DESTDIR}/bin/ce_db_merge network -from_ascii pageview.types.ce
