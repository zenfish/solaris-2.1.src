#
# @(#)Makefile	2.19 29 Oct 1991 Copyright 1990 Sun Microsystems, Inc.
#

CMDS    = colorchooser
C_FILES = colorchooser.c color_props.c color.c color_tt.c dragdrop.c
H_FILES = colorchooser.h color.h color_tt.h
O_FILES = $(C_FILES:.c=.o)
ICONS   = preview.icon source.ptr.icon
MANSECT = 1

#
# ToolTalk requires the C++ and tooltalk libraries linked in.
#
MY_LIBS = -ltt

#
# Needed by Makefile.master
#
INFOFILE= colorchooser.info

#
# Merge Tooltalk into Classing Engine
#
CEPATH=../ce
COLOR_TYPES=colorchooser.types
#TT_TYPE_COMP=../tooltalk/src/type_comp/tt_type_comp
#CE_DB_MERGE=../ce/ce_db_merge

#
# Make sure all target is before Makefile.master
#
all: $(CMDS) colorchooser.types.ce

PATH_TO_SUBROOT=../..
include $(PATH_TO_SUBROOT)/Makefile.master
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = colorchooser.message
CFILESALL = ${C_FILES}

CC = $(ACC)

.KEEP_STATE:

.c.o:	
	$(CC) $(CFLAGS_NOT_ROI_DATA) -c $<

$(CMDS): $(ICONS) $(H_FILES) $(C_FILES) $(O_FILES)
	$(CC) $(LDFLAGS) $(CFLAGS_NOT_ROI_DATA) -o $@ $(O_FILES) $(MY_LIBS) $(LIBS) 

colorchooser.types.ce: $(COLOR_TYPES)
	$(TT_TYPE_COMP) colorchooser.types
#	CEPATH=../ce ; export CEPATH ; $(CE_DB_MERGE) network -from_ascii colorchooser.types.ce

install: $(CMDS) install_bins install_subdir_info install_types install_man strings_single_domain

install_man:: colorchooser.1 
	if [ ! -d ${MANDIR}/man${MANSECT} ]; then \
		mkdir -p ${MANDIR}/man${MANSECT}; \
	fi
	install -m 644 colorchooser.1 ${MANDIR}/man${MANSECT}/colorchooser.${MANSECT}

#
# Needed by Makefile.master
#
install_sources:

install_types:  colorchooser.types.ce
	CEPATH=${DESTDIR}/lib/cetables; export CEPATH; \
	${DESTDIR}/bin/ce_db_merge network -from_ascii colorchooser.types.ce

clean:	
	-rm -f core errs *.o *% *.BAK  colorchooser *.pg *~ #*# .make.state *.ce
	sccs clean ;
